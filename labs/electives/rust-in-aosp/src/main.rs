//! Minimal Rust native daemon starter for AOSP userspace (elective).
//! Note: On Android, initialize `logger::init(...)` via `liblogger` so
//! `log::info!` routes to logcat; on host Cargo builds, logs are no-ops
//! unless a logger backend is installed.

use log::info;

fn main() {
    info!("Rust native daemon initialized.");
    println!("[Rust Daemon] Initialized (build with Soong liblogger for logcat output).");
}
