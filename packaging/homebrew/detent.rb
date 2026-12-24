# Homebrew formula for Detent.
#
# This is the canonical source for the formula. It is head-only, as Xapiand's: nothing here pins a
# release, so nothing goes stale. Install it locally with:
#
#     brew install --HEAD ./packaging/homebrew/detent.rb
#
# The bottling workflow (.github/workflows/bottles.yml, .github/actions/build-bottle) copies it into
# Kronuz/homebrew-tap as Formula/detent.rb and injects the tag being built as a stable `url` with a
# fresh source `sha256` (and, for a dry run, a `version`), then merges the bottles' `bottle do` block.
class Detent < Formula
  desc "Runtime knobs: feature flags, kill switches and live settings"
  homepage "https://kronuz.com/Detent/"
  license "MIT"
  head "https://github.com/Kronuz/Detent.git", branch: "main"

  depends_on "cmake" => :build
  depends_on "ninja" => :build
  depends_on "lz4"
  depends_on "openssl@3"
  depends_on "zstd"

  uses_from_macos "zlib"

  def install
    args = %W[
      -DCMAKE_BUILD_TYPE=Release
      -DDETENT_BUILD_TESTS=OFF
      -DDETENT_BUILD_EXAMPLES=OFF
      -DDETENT_BUILD_BENCHMARKS=OFF
      -DDETENT_BUILD_RELAY=ON
      -DHOMEBREW_ALLOW_FETCHCONTENT=ON
      -DOPENSSL_ROOT_DIR=#{Formula["openssl@3"].opt_prefix}
    ]
    # Homebrew builds against the SDK matching the running macOS. Before macOS 26 that SDK ships
    # libc++ 19, which keeps std::jthread and stop tokens behind its experimental library; Detent's
    # configure check requires them.
    args << "-DCMAKE_CXX_FLAGS=-fexperimental-library" if OS.mac? && MacOS.version < :tahoe

    # Detent fetches its Kronuz-family dependencies (and standalone Asio) with FetchContent at the
    # manifest's pinned commits, which Homebrew traps by default. HOMEBREW_ALLOW_FETCHCONTENT is
    # Homebrew's sanctioned opt-out, the same one the Xapiand formula uses.
    system "cmake", "-S", ".", "-B", "build", "-GNinja", *args, *std_cmake_args
    system "cmake", "--build", "build", "--parallel", ENV.make_jobs.to_s
    system "cmake", "--install", "build"

    # The service templates name the /usr/local/bin prefix; these copies name this one.
    templates = Dir[pkgshare/"launchd/*.plist", pkgshare/"systemd/*.service", pkgshare/"rc.d/*"]
    inreplace templates, "/usr/local/bin/", "#{opt_bin}/", audit_result: false
  end

  def post_install
    (etc/"detent").mkpath
    (var/"log/detent").mkpath
  end

  service do
    run [opt_bin/"detent-agent"]
    keep_alive true
    log_path var/"log/detent/detent-agent.log"
    error_log_path var/"log/detent/detent-agent.log"
  end

  def caveats
    <<~EOS
      detent-agent delivers an authority's knobs to this host; `detent get NAME` reads them. First run,
      three commands, as you (never as root):
        detent-authority --daemonize
        detent set search:max_results '{"default":25}'
        detent get search:max_results
      The first founds an authority of one on 127.0.0.1 and its files in your state directory; the
      second publishes through it; the third starts the agent and prints 25.

      On macOS, `brew services start detent` runs detent-agent under launchd, which passes it no
      XDG_* variable: its state directory is ~/Library/Application Support/Detent/state whatever
      XDG_STATE_HOME your shell sets. Run the commands above with XDG_STATE_HOME unset for the
      service and your shell to share one.

      detent-authority and detent-relay are installed too. System service templates (launchd,
      systemd, rc.d) naming #{opt_bin} are in:
        #{opt_pkgshare}
    EOS
  end

  test do
    # A knob read with no agent: the reader returns the per-call default.
    assert_equal "7", shell_output("#{bin}/detent get app:on --generation-dir #{testpath}/none --default 7").strip
    # Each binary names its release: "<binary> <MAJOR.MINOR.PATCH> (<commit>)".
    %w[detent detent-agent detent-authority detent-relay].each do |binary|
      line = shell_output("#{bin}/#{binary} --version").chomp
      assert_match(/\A#{binary} \d+\.\d+\.\d+ \([0-9a-f]{7,40}\)\z/, line)
      assert_match(/\A#{binary} #{Regexp.escape(version.to_s)} /, line) if build.stable?
    end
  end
end
