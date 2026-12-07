// The stash-fit rows (docs/design/stash-fit.md): many producers insert keys, one consumer delivers
// them in key order, no cancel and no re-arm. Arms:
//   b, b2  stash, Xapiand's four levels (top 4,801 x 18 s), item pointers as values; one walk (b2: A/A)
//   bp     b with an event-loop consumer: peep for the next key, walk to its tick, repeat
//   w      wheel::timer_wheel, arm_remote, consumer expire(t), t = next()
//   h      64-stripe intrusive inbox feeding a 4-ary min-heap the consumer owns
//   m      std::priority_queue behind one std::mutex
// Modes, one result line each:
//   fit ARM P N DIST      P producers file N keys (DIST: uniform, tail, cluster), then one consumer drains
//   fitmem ARM P N DIST   (COUNT_HEAP build) entry bytes and peak structure heap per key
//   live ARM P N RATE     P paced producers insert N keys at RATE keys/s in all while the consumer ticks every 1 ms
//   fittest               every arm against the checks, small
#define main wheel_vs_stash_main
#include "wheel_vs_stash.cc"
#undef main

#include <mutex>
#include <queue>

namespace {
constexpr u64 never = ~u64{0};

// ---- b: stash -------------------------------------------------------------------------------
// The deadline is the item's whole payload; stash's walk tests `**value`, so a live item is nonzero.
struct item {
	u64 deadline = 0;
	explicit operator bool() const noexcept { return deadline != 0; }
};
// stash-niche.md's levels: the top level one slot wider than Xapiand's, so 24 h fits from any base.
template <class Leaf>
using fit_levels = StashSlots<StashSlots<StashSlots<StashSlots<Leaf, 10, 1 * ms, 50>, 10, 50 * ms, 10>, 12, 500 * ms, 36>,
	4801, 18000 * ms, 4801>;
struct arm_b {
	using entry = item;
	static constexpr const char* shape = "stash.h, four levels (top 4,801 x 18 s), item* values";
	std::unique_ptr<fit_levels<StashValues<item*, 10>>> q = std::make_unique<fit_levels<StashValues<item*, 10>>>();
	StashContext ctx, cctx;
	explicit arm_b(u64 base) : ctx(base), cctx(base) {}
	static u64 deadline(const entry& e) { return e.deadline; }
	void insert(entry& e, u64 d) {
		e.deadline = d;
		CHECK(q->add(ctx, d, &e) == stash_result::placed);
	}
	// scheduler's pass (scheduler.h:609-611): checkpoint, walk what is due (one tick short of now), clean.
	template <class F>
	std::size_t drain_to(u64 now, F&& f) {
		auto first = ctx.atom_first_valid_key.load();
		if (first < cctx.atom_first_valid_key.load()) { cctx.atom_first_valid_key = first; }
		cctx.atom_last_valid_key = ctx.atom_last_valid_key.load();
		ctx.op = StashContext::Operation::walk;
		ctx.pending_floor = StashContext::IDLE;
		ctx.begin_key = ctx.atom_first_valid_key.load();
		ctx.end_key = now + 1 - ms;
		item* e = nullptr;
		std::size_t n = 0;
		while (q->next(ctx, &e)) {
			f(*e);
			++n;
		}
		cctx.op = StashContext::Operation::clean;
		cctx.begin_key = cctx.atom_first_valid_key.load();
		cctx.end_key = ctx.atom_first_valid_key.load();
		item* ignored = nullptr;
		q->next(cctx, &ignored);
		return n;
	}
	// The next wake: peep from first_valid with no upper bound (scheduler.h:241-247 bounds it), then
	// the time whose walk covers that key's whole tick.
	u64 next_wake() {
		ctx.op = StashContext::Operation::peep;
		ctx.begin_key = ctx.atom_first_valid_key.load();
		ctx.end_key = 0;
		item* e = nullptr;
		if (!q->next(ctx, &e)) { return never; }
		return (e->deadline / ms + 2) * ms - 1;
	}
};

// ---- w: the wheel library -------------------------------------------------------------------
struct arm_w {
	using entry = wheel::timer_entry;
	static constexpr const char* shape = "wheel::timer_wheel: 4,096 x 1 ms + six upper levels, 64-stripe inbox";
	std::unique_ptr<wheel::timer_wheel> w;
	explicit arm_w(u64 base) : w(std::make_unique<wheel::timer_wheel>(base)) {}
	static u64 deadline(const entry& e) { return e.deadline; }
	void insert(entry& e, u64 d) { w->arm_remote(e, d); }
	template <class F>
	std::size_t drain_to(u64 now, F&& f) { return w->expire(now, [&](entry& e) { f(e); }); }
	u64 next_wake() const { return w->next(); }  // 0 while the inbox holds arms: expire files them
};

// ---- h: inbox plus 4-ary heap ---------------------------------------------------------------
struct hnode {
	hnode* next = nullptr;
	u64 deadline = 0;
};
struct arm_h {
	using entry = hnode;
	static constexpr const char* shape = "64-stripe intrusive inbox (one CAS) + consumer-owned 4-ary min-heap of (key, node*)";
	static constexpr std::size_t stripes = 64;
	struct alignas(64) stripe {
		std::atomic<hnode*> head{nullptr};
	};
	std::unique_ptr<stripe[]> inbox = std::make_unique<stripe[]>(stripes);
	std::atomic<u64> queued{0};
	std::vector<std::pair<u64, hnode*>> heap;
	explicit arm_h(u64) {}
	static u64 deadline(const entry& e) { return e.deadline; }
	static std::size_t my_stripe() {
		static std::atomic<std::size_t> taken{0};
		thread_local const std::size_t s = taken.fetch_add(1, std::memory_order_relaxed) % stripes;
		return s;
	}
	void insert(entry& e, u64 d) {
		e.deadline = d;
		const std::size_t s = my_stripe();
		auto& head = inbox[s].head;
		hnode* first = head.load(std::memory_order_relaxed);
		do {
			e.next = first;
		} while (!head.compare_exchange_weak(first, &e, std::memory_order_release, std::memory_order_relaxed));
		if (!first) { queued.fetch_or(u64{1} << s, std::memory_order_release); }
	}
	void push(u64 k, hnode* e) {
		heap.emplace_back(k, e);
		std::size_t i = heap.size() - 1;
		const auto x = heap[i];
		while (i > 0) {
			const std::size_t p = (i - 1) / 4;
			if (heap[p].first <= x.first) { break; }
			heap[i] = heap[p];
			i = p;
		}
		heap[i] = x;
	}
	hnode* pop() {
		hnode* top = heap[0].second;
		const auto x = heap.back();
		heap.pop_back();
		const std::size_t n = heap.size();
		if (n) {
			std::size_t i = 0;
			for (;;) {
				const std::size_t c = 4 * i + 1;
				if (c >= n) { break; }
				std::size_t m = c;
				const std::size_t end = std::min(c + 4, n);
				for (std::size_t j = c + 1; j < end; ++j) {
					if (heap[j].first < heap[m].first) { m = j; }
				}
				if (heap[m].first >= x.first) { break; }
				heap[i] = heap[m];
				i = m;
			}
			heap[i] = x;
		}
		return top;
	}
	void file() {
		if (!queued.load(std::memory_order_relaxed)) { return; }
		for (u64 bits = queued.exchange(0, std::memory_order_acquire); bits; bits &= bits - 1) {
			auto& head = inbox[static_cast<std::size_t>(std::countr_zero(bits))].head;
			for (hnode* e = head.exchange(nullptr, std::memory_order_acquire); e;) {
				hnode* following = e->next;
				push(e->deadline, e);
				e = following;
			}
		}
	}
	template <class F>
	std::size_t drain_to(u64 now, F&& f) {
		file();
		std::size_t n = 0;
		while (!heap.empty() && heap[0].first <= now) {
			f(*pop());
			++n;
		}
		return n;
	}
	u64 next_wake() {
		file();
		return heap.empty() ? never : heap[0].first;
	}
};

// ---- m: mutex plus binary heap --------------------------------------------------------------
struct arm_m {
	using entry = item;
	static constexpr const char* shape = "std::priority_queue<(key, item*)> behind one std::mutex";
	std::mutex mu;
	std::priority_queue<std::pair<u64, item*>, std::vector<std::pair<u64, item*>>, std::greater<>> q;
	explicit arm_m(u64) {}
	static u64 deadline(const entry& e) { return e.deadline; }
	void insert(entry& e, u64 d) {
		e.deadline = d;
		std::lock_guard lock(mu);
		q.emplace(d, &e);
	}
	template <class F>
	std::size_t drain_to(u64 now, F&& f) {
		std::lock_guard lock(mu);
		std::size_t n = 0;
		while (!q.empty() && q.top().first <= now) {
			item* e = q.top().second;
			q.pop();
			f(*e);
			++n;
		}
		return n;
	}
	u64 next_wake() {
		std::lock_guard lock(mu);
		return q.empty() ? never : q.top().first;
	}
};

// ---- keys -------------------------------------------------------------------------------------
constexpr u64 day_ms = 86'400'000;
// Offsets past the base: uniform over [1 ms, 24 h); tail: 90% in [1 ms, 1 s), 10% in [1 s, 24 h);
// cluster: 2^k s for k in 0..6, plus [0, 10 ms).
std::vector<u64> offsets(std::string_view dist, std::size_t n, u64 seed) {
	std::mt19937_64 random(seed);
	std::vector<u64> out(n);
	for (auto& o : out) {
		if (dist == "uniform") {
			o = 1 * ms + random() % ((day_ms - 1) * ms);
		} else if (dist == "tail") {
			o = random() % 10 ? 1 * ms + random() % (999 * ms) : 1000 * ms + random() % ((day_ms - 1000) * ms);
		} else if (dist == "cluster") {
			o = (u64{1} << (random() % 7)) * 1000 * ms + random() % (10 * ms);
		} else {
			std::fprintf(stderr, "unknown distribution %.*s (uniform, tail, cluster)\n", int(dist.size()), dist.data());
			std::exit(2);
		}
	}
	return out;
}

// ---- fill then drain ----------------------------------------------------------------------------
struct fit_result {
	double insert_ns = 0, drain_ns = 0;
	std::size_t delivered = 0, early = 0, twice = 0, disordered = 0, wakes = 0, empty_wakes = 0;
	double heap_fill = 0, heap_peak = 0;
};

double median_per(std::vector<u64> elapsed, std::size_t per) {
	std::sort(elapsed.begin(), elapsed.end());
	const std::size_t p = elapsed.size();
	const double mid = p % 2 ? static_cast<double>(elapsed[p / 2]) : (static_cast<double>(elapsed[p / 2 - 1]) + static_cast<double>(elapsed[p / 2])) / 2.0;
	return mid / static_cast<double>(per);
}

// `walk` drains with one walk to the end (b, b2); otherwise the consumer wakes at next_wake() until never.
template <class C>
fit_result fit_run(bool walk, std::size_t producers, std::size_t total, std::string_view dist, bool drain) {
	const std::size_t per = total / producers;
	total = per * producers;
	const auto off = offsets(dist, total, total * 31 + dist.size());
	std::vector<typename C::entry> entries(total);
	fit_result out;
#ifdef COUNT_HEAP
	const auto heap0 = probe::heap();
#endif
	auto owner = std::make_unique<C>(manual_base);
	C& c = *owner;
	std::atomic<std::size_t> ready{0};
	std::atomic<bool> go{false};
	std::vector<u64> elapsed(producers);
	std::vector<std::thread> threads;
	for (std::size_t p = 0; p < producers; ++p) {
		threads.emplace_back([&, p] {
			ready.fetch_add(1);
			while (!go.load(std::memory_order_acquire)) {}
			const u64 t0 = now_ns();
			for (std::size_t k = 0; k < per; ++k) {
				const std::size_t i = p * per + k;
				c.insert(entries[i], manual_base + off[i]);
			}
			elapsed[p] = now_ns() - t0;
		});
	}
	while (ready.load() != producers) {}
	go.store(true, std::memory_order_release);
	for (auto& t : threads) { t.join(); }
	out.insert_ns = median_per(elapsed, per);
#ifdef COUNT_HEAP
	out.heap_fill = static_cast<double>(probe::heap() - heap0);
	if (!walk) { (void)c.next_wake(); }  // h files its inbox into its heap here: the peak
	out.heap_peak = std::max(out.heap_fill, static_cast<double>(probe::heap() - heap0));
#endif
	if (!drain) { return out; }
	std::vector<bool> seen(total, false);
	u64 last_tick = 0;
	auto deliver = [&](typename C::entry& e, u64 now) {
		const std::size_t i = static_cast<std::size_t>(&e - entries.data());
		const u64 d = C::deadline(e);
		out.early += d > now;
		out.twice += seen[i];
		seen[i] = true;
		out.disordered += d / ms < last_tick;
		last_tick = std::max(last_tick, d / ms);
		++out.delivered;
	};
	const u64 t0 = now_ns();
	if (walk) {
		const u64 end = manual_base + day_ms * ms + 2 * ms;
		c.drain_to(end, [&](auto& e) { deliver(e, end); });
		out.wakes = 1;
	} else {
		for (u64 t = c.next_wake(); t != never; t = c.next_wake()) {
			const std::size_t fired = c.drain_to(t, [&](auto& e) { deliver(e, t); });
			++out.wakes;
			out.empty_wakes += fired == 0;
		}
	}
	out.drain_ns = static_cast<double>(now_ns() - t0) / static_cast<double>(out.delivered ? out.delivered : 1);
	return out;
}

template <class C>
void fit(std::string_view arm, bool walk, std::size_t producers, std::size_t total, std::string_view dist) {
	std::printf("config row=fit arm=%.*s consumer=%s producers=%zu total=%zu dist=%.*s shape=\"%s\" entry_bytes=%zu clock=manual base_ns=%llu hw_threads=%u\n",
		int(arm.size()), arm.data(), walk ? "walk" : "wake", producers, total, int(dist.size()), dist.data(), C::shape, sizeof(typename C::entry),
		static_cast<unsigned long long>(manual_base), std::thread::hardware_concurrency());
	std::printf("start=%s\n", utc().c_str());
	const u64 started = now_ns();
	const auto r = fit_run<C>(walk, producers, total, dist, true);
	std::printf("timed_s=%.3f\n", (now_ns() - started) / 1e9);
	const std::size_t n = total / producers * producers;
	const bool valid = r.early == 0 && r.twice == 0 && r.disordered == 0 && r.delivered == n;
	std::printf("row=fit arm=%.*s dist=%.*s p=%zu n=%zu insert_ns=%.2f drain_ns=%.2f cost_ns=%.2f delivered=%zu early=%zu twice=%zu disordered=%zu wakes=%zu empty_wakes=%zu valid=%d\n",
		int(arm.size()), arm.data(), int(dist.size()), dist.data(), producers, n, r.insert_ns, r.drain_ns, r.insert_ns + r.drain_ns,
		r.delivered, r.early, r.twice, r.disordered, r.wakes, r.empty_wakes, int(valid));
	std::printf("end=%s\n", utc().c_str());
	CHECK(valid);
}

template <class C>
void fitmem(std::string_view arm, bool walk, std::size_t producers, std::size_t total, std::string_view dist) {
#ifndef COUNT_HEAP
	(void)arm; (void)walk; (void)producers; (void)total; (void)dist;
	std::fprintf(stderr, "fitmem needs the COUNT_HEAP build\n");
	std::exit(2);
#else
	const auto r = fit_run<C>(walk, producers, total, dist, false);
	const double n = static_cast<double>(total / producers * producers);
	std::printf("row=fitmem arm=%.*s dist=%.*s p=%zu n=%zu entry_bytes=%zu heap_fill_per_key=%.2f heap_peak_per_key=%.2f total_per_key=%.2f\n",
		int(arm.size()), arm.data(), int(dist.size()), dist.data(), producers, total / producers * producers, sizeof(typename C::entry),
		r.heap_fill / n, r.heap_peak / n, sizeof(typename C::entry) + r.heap_peak / n);
	CHECK(r.heap_peak > 0);
#endif
}

// ---- live: producers overlap the consumer --------------------------------------------------------
struct live_result {
	double producer_ns = 0, consumer_ns = 0, max_late_ms = 0, span_ms = 0;
	std::size_t delivered = 0, early = 0, twice = 0, ticks = 0, empty_ticks = 0;
};

// P producers insert N keys in all at RATE keys/s, in batches of 64 with a sleep between, each key at
// now + [1 ms, 1 s); the consumer drains what is due every 1 ms on steady_clock. Busy time is the
// time inside the insert and drain calls.
template <class C>
live_result live_run(std::size_t producers, std::size_t total, double rate) {
	constexpr std::size_t batch = 64;
	const std::size_t per = total / producers;
	total = per * producers;
	std::mt19937_64 random(total + producers);
	std::vector<u64> off(total);
	for (auto& o : off) { o = 1 * ms + random() % (999 * ms); }
	std::vector<typename C::entry> entries(total);
	const u64 base = now_ns();
	auto owner = std::make_unique<C>(base);
	C& c = *owner;
	const double gap_ns = static_cast<double>(batch) * static_cast<double>(producers) * 1e9 / rate;  // a producer's batch period
	std::atomic<std::size_t> ready{0};
	std::atomic<bool> go{false};
	std::atomic<u64> start{0};
	std::vector<u64> busy(producers, 0);
	std::vector<std::thread> threads;
	for (std::size_t p = 0; p < producers; ++p) {
		threads.emplace_back([&, p] {
			ready.fetch_add(1);
			while (!go.load(std::memory_order_acquire)) {}
			// Producers start spread over one period, so the batches interleave.
			const u64 t0 = start.load() + static_cast<u64>(gap_ns * static_cast<double>(p) / static_cast<double>(producers));
			for (std::size_t k = 0, j = 0; k < per; k += batch, ++j) {
				std::this_thread::sleep_until(std::chrono::steady_clock::time_point(std::chrono::nanoseconds(t0 + static_cast<u64>(gap_ns * static_cast<double>(j)))));
				const u64 b0 = now_ns();
				const std::size_t end = std::min(per, k + batch);
				for (std::size_t q = k; q < end; ++q) {
					const std::size_t i = p * per + q;
					c.insert(entries[i], b0 + off[i]);
				}
				busy[p] += now_ns() - b0;
			}
		});
	}
	while (ready.load() != producers) {}
	live_result out;
	std::vector<bool> seen(total, false);
	u64 consumer_busy = 0, max_late = 0;
	start.store(now_ns());
	go.store(true, std::memory_order_release);
	const u64 started = start.load();
	while (out.delivered < total) {
		const u64 t = now_ns();
		if (t - started > 30'000 * ms) { break; }  // a lost key: report it rather than hang
		u64 earliest = never;
		const std::size_t fired = c.drain_to(t, [&](typename C::entry& e) {
			const std::size_t i = static_cast<std::size_t>(&e - entries.data());
			const u64 d = C::deadline(e);
			out.early += d > t;
			out.twice += seen[i];
			seen[i] = true;
			earliest = std::min(earliest, d);
			++out.delivered;
		});
		const u64 t1 = now_ns();
		consumer_busy += t1 - t;
		++out.ticks;
		out.empty_ticks += fired == 0;
		if (fired) { max_late = std::max(max_late, t1 - std::min(t1, earliest)); }
		std::this_thread::sleep_until(std::chrono::steady_clock::time_point(std::chrono::nanoseconds((t / ms + 1) * ms)));
	}
	out.span_ms = static_cast<double>(now_ns() - started) / 1e6;
	for (auto& th : threads) { th.join(); }
	u64 producer_busy = 0;
	for (auto b : busy) { producer_busy += b; }
	out.producer_ns = static_cast<double>(producer_busy) / static_cast<double>(total);
	out.consumer_ns = static_cast<double>(consumer_busy) / static_cast<double>(total);
	out.max_late_ms = static_cast<double>(max_late) / 1e6;
	return out;
}

template <class C>
void live(std::string_view arm, std::size_t producers, std::size_t total, double rate) {
	std::printf("config row=live arm=%.*s producers=%zu total=%zu rate=%.0f window_ms=1000 tick_ms=1 shape=\"%s\" entry_bytes=%zu clock=steady hw_threads=%u\n",
		int(arm.size()), arm.data(), producers, total, rate, C::shape, sizeof(typename C::entry), std::thread::hardware_concurrency());
	std::printf("start=%s\n", utc().c_str());
	const double ghz0 = core_ghz();
	const u64 started = now_ns();
	const auto r = live_run<C>(producers, total, rate);
	std::printf("timed_s=%.3f\n", (now_ns() - started) / 1e9);
	const double ghz1 = core_ghz();
	const std::size_t n = total / producers * producers;
	const bool valid = r.early == 0 && r.twice == 0 && r.delivered == n;
	std::printf("row=live arm=%.*s p=%zu n=%zu rate=%.0f producer_ns=%.2f consumer_ns=%.2f cost_ns=%.2f max_late_ms=%.3f span_ms=%.1f ticks=%zu empty_ticks=%zu delivered=%zu early=%zu twice=%zu valid=%d ghz0=%.2f ghz1=%.2f\n",
		int(arm.size()), arm.data(), producers, n, rate, r.producer_ns, r.consumer_ns, r.producer_ns + r.consumer_ns, r.max_late_ms, r.span_ms,
		r.ticks, r.empty_ticks, r.delivered, r.early, r.twice, int(valid), ghz0, ghz1);
	std::printf("end=%s\n", utc().c_str());
	CHECK(valid);
}

// ---- dispatch -----------------------------------------------------------------------------------
template <class F>
auto fit_dispatch(std::string_view arm, F&& f) {
	if (arm == "b" || arm == "b2") { return f(static_cast<arm_b*>(nullptr), true); }
	if (arm == "bp") { return f(static_cast<arm_b*>(nullptr), false); }
	if (arm == "w") { return f(static_cast<arm_w*>(nullptr), false); }
	if (arm == "h") { return f(static_cast<arm_h*>(nullptr), false); }
	if (arm == "m") { return f(static_cast<arm_m*>(nullptr), false); }
	std::fprintf(stderr, "unknown arm %.*s (b, b2, bp, w, h or m)\n", int(arm.size()), arm.data());
	std::exit(2);
}

// Every arm over every distribution and producer count, small, then a short live run: exactly once,
// never early, in tick order, every key delivered.
void fittest() {
	for (std::string_view arm : {"b", "bp", "w", "h", "m"}) {
		for (std::string_view dist : {"uniform", "tail", "cluster"}) {
			for (std::size_t p : {1, 4, 14}) {
				fit_dispatch(arm, [&](auto* tag, bool walk) {
					using C = std::remove_pointer_t<decltype(tag)>;
					const auto r = fit_run<C>(walk, p, 14'000, dist, true);
					CHECK(r.early == 0 && r.twice == 0 && r.disordered == 0 && r.delivered == 14'000 / p * p);
				});
			}
		}
		if (arm != "bp") {
			fit_dispatch(arm, [&](auto* tag, bool) {
				using C = std::remove_pointer_t<decltype(tag)>;
				const auto r = live_run<C>(4, 20'000, 100'000);
				CHECK(r.early == 0 && r.twice == 0 && r.delivered == 20'000);
			});
		}
		std::printf("test fit arm=%.*s ok\n", int(arm.size()), arm.data());
	}
	{  // a missing key is caught: the h arm's heap loses one
		arm_h c(manual_base);
		std::vector<hnode> e(3);
		for (std::size_t i = 0; i < 3; ++i) { c.insert(e[i], manual_base + (i + 1) * ms); }
		c.file();
		c.heap.pop_back();
		std::size_t n = 0;
		for (u64 t = c.next_wake(); t != never; t = c.next_wake()) { n += c.drain_to(t, [](hnode&) {}); }
		CHECK(n == 2);
		std::printf("test missing-detected ok\n");
	}
	{  // stash's peep finds the earliest key, and its wake covers that key's tick
		arm_b c(manual_base);
		std::vector<item> e(3);
		c.insert(e[0], manual_base + 50 * ms + 7);
		c.insert(e[1], manual_base + 9 * ms + 3);
		c.insert(e[2], manual_base + 30'000 * ms);
		const u64 t = c.next_wake();
		CHECK(t == manual_base + 11 * ms - 1);
		std::size_t n = c.drain_to(t, [&](item& x) { CHECK(&x == &e[1]); });
		CHECK(n == 1);
		std::printf("test peep-wake ok\n");
	}
	std::printf("test all ok\n");
}
}  // namespace

int main(int argc, char** argv) {
	std::setvbuf(stdout, nullptr, _IOLBF, 0);
	const std::string_view mode = argc > 1 ? argv[1] : "";
	if (mode == "fittest") {
		fittest();
		return 0;
	}
	if (argc < 6 || (mode != "fit" && mode != "fitmem" && mode != "live")) {
		std::fprintf(stderr, "usage: %s fit|fitmem ARM P N DIST | live ARM P N RATE | fittest\n", argv[0]);
		return 2;
	}
	const std::string_view arm = argv[2];
	const std::size_t p = std::strtoull(argv[3], nullptr, 10), n = std::strtoull(argv[4], nullptr, 10);
	CHECK(p > 0 && n >= p);
	fit_dispatch(arm, [&](auto* tag, bool walk) {
		using C = std::remove_pointer_t<decltype(tag)>;
		if (mode == "fit") { fit<C>(arm, walk, p, n, argv[5]); }
		else if (mode == "fitmem") { fitmem<C>(arm, walk, p, n, argv[5]); }
		else {
			CHECK(arm != "bp");  // the live consumer ticks; bp is a fill-then-drain consumer
			live<C>(arm, p, n, std::strtod(argv[5], nullptr));
		}
	});
	return 0;
}
