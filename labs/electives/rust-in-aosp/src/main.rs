//! Minimal Rust native daemon starter for AOSP userspace (elective).
//! Note: On Android, initialize `logger::init(...)` via `liblogger` so
//! `log::info!` routes to logcat; on host Cargo builds, logs are no-ops
//! unless a logger backend is installed.

use log::info;

const SERVICE_TAG: &str = "rust_native_daemon";

fn startup_banner(tag: &str) -> String {
    format!("[Rust Daemon] Initialized {tag} (build with Soong liblogger for logcat output).")
}

fn main() {
    #[cfg(target_os = "android")]
    logger::init(
        logger::Config::default()
            .with_tag_on_device(SERVICE_TAG)
            .with_max_level(log::LevelFilter::Info),
    );
    info!("Rust native daemon initialized.");
    println!("{}", startup_banner(SERVICE_TAG));
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn service_tag_is_non_empty_and_within_logcat_limit() {
        assert!(!SERVICE_TAG.is_empty());
        // AOSP liblog recommends keeping runtime log tags <= 23/24 characters.
        assert!(SERVICE_TAG.len() <= 23);
    }

    #[test]
    fn startup_banner_contains_service_tag() {
        let banner = startup_banner(SERVICE_TAG);
        assert!(banner.contains(SERVICE_TAG));
        assert!(banner.contains("liblogger"));
    }
}
