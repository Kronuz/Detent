#include "detent_distribution_http/session_request.hh"
#include <iostream>
#include <source_location>

namespace d = detent::distribution;
namespace h = detent::distribution_http;
void check(bool value, std::source_location where = std::source_location::current()) {
	if (!value)
		throw std::runtime_error("session request invariant at " + std::to_string(where.line()));
}
std::string identity(char value, std::size_t length = 32) { return "\"" + std::string(length, value) + "\""; }
std::shared_ptr<d::OwnedBuffer> body(std::shared_ptr<d::StorageLedger> account, std::string_view bytes) {
	auto result = d::make_owned_buffer(account, bytes.size());
	result->append(bytes);
	result->seal();
	return result;
}
int main() {
	try {
		auto account = std::make_shared<d::StorageLedger>(16 * 1024 * 1024);
		{
			d::RetirementRuntime runtime(account);
			auto domain = runtime.domain(account, 64);
			std::string open = "{\"profile\":1,\"coding\":\"zstd\",\"namespaces\":[[\"app\"],[\"z\"]]}";
			auto input = body(account, open);
			std::weak_ptr<d::OwnedBuffer> original = input;
			auto parsed = h::parse_session_request(domain, h::RequestKind::Open, input);
			input.reset();
			check(!original.expired());
			const auto &request = parsed->request();
			check(request.compressed && request.positions.size() == 2);
			check(request.positions[0].name == "app" && request.positions[1].name == "z");
			parsed.reset();
			parsed = h::parse_session_request(
				domain, h::RequestKind::Close, body(account, "{\"session\":" + identity('a') + "}"));
			check(parsed->request().kind == h::RequestKind::Close);
			parsed.reset();
			const std::string removed = ",\"version\":2"; // the field no session body carries
			const auto next = "{\"session\":" + identity('a') + ",\"namespaces\":[[\"a\"]],\"seal\":0";
			for (auto malformed : {next + ",\"seal\":0}", next + ",\"extra\":0}",
								   next + removed + "}",
								   "{\"session\":" + identity('A') + ",\"namespaces\":[[\"a\"]],\"seal\":0}",
								   "{\"session\":" + identity('0') + ",\"namespaces\":[[\"a\"]],\"seal\":0}",
								   next + ",\"wait_ms\":30001}",
								   std::string(65, '[') + "0" + std::string(65, ']'), std::string("{}\0", 3)}) {
				bool refused = false;
				try {
					h::parse_session_request(domain, h::RequestKind::Next, body(account, malformed));
				} catch (const std::invalid_argument &) {
					refused = true;
				}
				check(refused);
			}
			std::string names;
			for (unsigned i = 0; i < 4096; ++i) {
				if (i)
					names += ',';
				const auto number = std::to_string(i);
				names += "[\"ns" + std::string(4 - number.size(), '0') + number + "\"]";
			}
			open = "{\"profile\":1,\"coding\":\"raw\",\"namespaces\":[" + names + "]}";
			parsed = h::parse_session_request(domain, h::RequestKind::Open, body(account, open));
			check(parsed->request().positions.size() == 4096 && !parsed->request().compressed);
			std::cout << "{\"namespaces\":4096,\"parser_capacity\":" << parsed->storage_capacity() << "}\n";
			parsed.reset();
			bool refused = false;
			try {
				h::parse_session_request(domain, h::RequestKind::Open, body(account, open),
										 {16, 4096, 30000});
			} catch (const std::invalid_argument &) {
				refused = true;
			}
			check(refused);
			auto pressure_account = std::make_shared<d::StorageLedger>(1024 * 1024);
			{
				d::RetirementRuntime pressure_runtime(pressure_account);
				auto pressure_domain = pressure_runtime.domain(pressure_account, 4);
				auto input = body(pressure_account, "{\"session\":" + identity('a') + "}");
				auto full = pressure_account->admit(pressure_account->limit() - pressure_account->used());
				refused = false;
				try {
					h::parse_session_request(pressure_domain, h::RequestKind::Close, input);
				} catch (const d::StoragePressure &) {
					refused = true;
				}
				check(refused && input->sealed());
				full.reset();
				input.reset();
				pressure_domain.close().wait();
			}
			check(pressure_account->used() == 0);
			{
				auto worker_result = h::parse_session_request(account, h::RequestKind::Open, open);
				open.clear();
				check(worker_result->request().positions.size() == 4096);
				check(!worker_result->request().positions.front().name.empty());
			}

			// W5: [{name, cursor}] under the request's cluster, or `all` with a directory cursor.
			{
				auto v2 = [&](h::RequestKind kind, const std::string &json) {
					return h::parse_session_request(domain, kind, body(account, json));
				};
				auto refused_v2 = [&](h::RequestKind kind, const std::string &json) {
					try {
						v2(kind, json);
					} catch (const std::invalid_argument &) {
						return true;
					}
					return false;
				};
				// A refusal names the field.
				auto message_v2 = [&](h::RequestKind kind, const std::string &json) {
					try {
						v2(kind, json);
					} catch (const std::invalid_argument &error) {
						return std::string(error.what());
					}
					return std::string();
				};
				const auto session = "{\"session\":" + identity('a');
				check(message_v2(h::RequestKind::Close, session + ",\"extra\":1}") ==
					  R"(session: unknown field "extra")");
				check(message_v2(h::RequestKind::Close, session + ",\"session\":" + identity('b') + "}") ==
					  R"(session: duplicate field "session")");
				check(message_v2(h::RequestKind::Close, "{}") == R"(session: missing field "session")");
				check(message_v2(h::RequestKind::Close, session + ",\"namespaces\":[]}") ==
					  R"(session: unknown field "namespaces")");
				check(message_v2(h::RequestKind::Next, session + ",\"namespaces\":[[\"a\"]]}") ==
					  R"(session: missing field "seal")");
				check(message_v2(h::RequestKind::Close, session + ",\"a\\u0001\\\"\":1}") ==
					  R"(session: unknown field "a\x01\"")");
				// A client's key is echoed escaped and capped at 64 bytes.
				check(message_v2(h::RequestKind::Close, session + ",\"a\\u0001\\\"" + std::string(1000, 'b') + "\":1}") ==
					  "session: unknown field \"a\\x01\\\"" + std::string(64 - 3, 'b') + "...\"");
				auto opened = v2(h::RequestKind::Open,
								 "{\"profile\":1,\"coding\":\"zstd\",\"cluster\":" + identity('1') +
									 ",\"namespaces\":[[\"app\"],[\"pay\"," + identity('2') + ",41]],\"all\":7,"
									 "\"wait_ms\":0}");
				const auto &request = opened->request();
				check(request.compressed && request.wait_ms == 0);
				check(request.positions.size() == 2 && request.positions[0].name == "app" &&
					  !request.positions[0].cursor && request.positions[1].name == "pay");
				d::Identity one, two;
				one.fill('\x11');
				two.fill('\x22');
				check(request.positions[1].cursor == d::NamespaceCursor{one, two, 41});
				check(request.all == d::DirectoryCursor{one, 7});
				opened.reset();
				// A first start: no cluster, no store, everything granted from the directory's start.
				opened = v2(h::RequestKind::Open,
							"{\"profile\":1,\"coding\":\"raw\",\"namespaces\":[],\"all\":0}");
				check(opened->request().positions.empty() && opened->request().all == d::DirectoryCursor{} &&
					  opened->request().wait_ms == 30000 && !opened->request().pages &&
					  opened->request().records.empty());
				opened.reset();
				opened = v2(h::RequestKind::Next, "{\"session\":" + identity('a') + ",\"cluster\":" +
													  identity('1') + ",\"namespaces\":[[\"pay\"," + identity('2') +
													  ",42]],\"wait_ms\":250,\"seal\":7}");
				check(opened->request().session[0] == '\xaa' && opened->request().positions.size() == 1 &&
					  opened->request().positions[0].cursor->position == 42 && !opened->request().all &&
					  opened->request().wait_ms == 250 && opened->request().seal == 7);
				opened.reset();
				// An agent's stamp (D164): the largest seal.
				opened = v2(h::RequestKind::Next, "{\"session\":" + identity('a') +
													  ",\"namespaces\":[[\"a\"]],\"seal\":18446744073709551615}");
				check(opened->request().seal == UINT64_MAX);
				opened.reset();
				// DD3: open asks for page transfers and names the namespaces asked as records; next does not.
				opened = v2(h::RequestKind::Open, "{\"profile\":1,\"coding\":\"raw\",\"namespaces\":[[\"a\"],"
												  "[\"b\"]],\"pages\":true,\"records\":[\"a\",\"z\"]}");
				check(opened->request().pages && opened->request().records.size() == 2 &&
					  opened->request().records[0] == "a" && opened->request().records[1] == "z");
				opened.reset();
				opened = v2(h::RequestKind::Close, "{\"session\":" + identity('a') + "}");
				check(opened->request().session[0] == '\xaa');
				opened.reset();
				const auto open2 = std::string("{\"profile\":1,\"coding\":\"raw\",");
				for (auto bad : {
						 open2 + "\"namespaces\":[[\"b\"],[\"a\"]]}",					   // out of order
						 open2 + "\"namespaces\":[[\"a\"],[\"a\"]]}",					   // duplicate
						 open2 + "\"namespaces\":[[\"a\"," + identity('2') + ",1]]}",		   // cursor, no cluster
						 open2 + "\"namespaces\":[],\"all\":3}",								   // directory, no cluster
						 open2 + "\"namespaces\":[]}",										   // follows nothing
						 open2 + "\"namespaces\":[[\"a\"," + identity('2') + "]]}",			   // arity
						 open2 + "\"namespaces\":[[\"a b\"]]}",								   // name
						 open2 + "\"namespaces\":[\"a\"]}",									   // v1 entry
						 open2 + "\"cluster\":" + identity('1') + ",\"namespaces\":[[\"a\"," + identity('0') +
							 ",1]]}",															   // zero incarnation
						 open2 + "\"namespaces\":[[\"a\"]],\"wait_ms\":30001}",			   // wait bound
						 open2 + "\"namespaces\":[[\"a\"]],\"scope\":" + identity('4', 64) + "}", // v1 field
						 open2 + "\"namespaces\":[[\"a\"]]" + removed + "}", // the removed version field
						 open2 + "\"namespaces\":[[\"a\"]],\"pages\":false}",						   // pages is true or absent
						 open2 + "\"namespaces\":[[\"a\"]],\"records\":[]}",						   // empty records
						 open2 + "\"namespaces\":[[\"a\"]],\"records\":[\"b\",\"a\"]}",			   // records out of order
						 open2 + "\"namespaces\":[[\"a\"]],\"records\":[\"a b\"]}",					   // records name
					 })
					check(refused_v2(h::RequestKind::Open, bad));
				const auto next2 = "{\"session\":" + identity('a') + ",\"namespaces\":[[\"a\"]]";
				check(refused_v2(h::RequestKind::Next, next2 + "}"));					   // no seal
				check(refused_v2(h::RequestKind::Next, next2 + ",\"seal\":-1}"));		   // seal not a count
				check(refused_v2(h::RequestKind::Next, next2 + ",\"seal\":\"1\"}"));	   // seal not a number
				check(refused_v2(h::RequestKind::Next, next2 + ",\"seal\":0,\"after\":1}")); // v1 field
				check(refused_v2(h::RequestKind::Next, next2 + ",\"seal\":0,\"pages\":true}")); // open only
				check(refused_v2(h::RequestKind::Next, next2 + ",\"seal\":0,\"records\":[\"a\"]}"));
				check(refused_v2(h::RequestKind::Close, "{\"session\":" + identity('a') +
															",\"namespaces\":[]}"));
			}
			check(h::classify_session_route("/distribution/session/next") == h::RequestKind::Next);
			check(!h::classify_session_route("/distribution/session/next/extra"));
			domain.close().wait();
			check(original.expired());
		}
		check(account->used() == 0);
		std::cout << "Strict request parsing, retained views, pressure and final drainage passed\n";
	} catch (const std::exception &error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
}
