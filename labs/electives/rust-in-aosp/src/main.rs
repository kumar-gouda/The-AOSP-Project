//! Minimal Rust native daemon starter for AOSP userspace (elective).
//! Note: On Android, initialize `logger::init(...)` via `liblogger` so
//! `log::info!` routes to logcat; on host Cargo builds, logs are no-ops
//! unless a logger backend is installed.

use log::info;

fn main() {
    #[cfg(target_os = "android")]
    logger::init(
        logger::Config::default()
            .with_tag_on_device("rust_native_daemon")
            .with_max_level(log::LevelFilter::Info),
    );
    info!("Rust native daemon initialized.");
    println!("[Rust Daemon] Initialized (build with Soong liblogger for logcat output).");
}
