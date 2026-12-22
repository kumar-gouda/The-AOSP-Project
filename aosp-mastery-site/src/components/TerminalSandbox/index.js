import React, {useState, useRef, useEffect} from 'react';
import clsx from 'clsx';
import styles from './styles.module.css';

/**
 * Interactive In-Browser Mock ADB / Fastboot Terminal Sandbox.
 * Simulates an Android developer workstation connected to an AOSP Cuttlefish/Pixel target.
 */

const DEFAULT_PROPERTIES = {
  'ro.build.version.release': '17',
  'ro.build.version.sdk': '37',
  'ro.product.model': 'Cuttlefish x86_64 phone',
  'ro.product.manufacturer': 'Google',
  'ro.product.device': 'vsoc_x86_64',
  'ro.boot.verifiedbootstate': 'green',
  'ro.boot.slot_suffix': '_a',
  'sys.boot_completed': '1',
  'init.svc.my_daemon': 'running',
  'init.svc.servicemanager': 'running',
  'init.svc.surfaceflinger': 'running',
  'vendor.cabinsense.enabled': '1',
};

const INITIAL_HISTORY = [
  {
    type: 'banner',
    text: [
      '=========================================================================',
      '  AOSP Mastery: In-Browser Mock ADB & Fastboot Sandbox',
      '  Connected Target: cuttlefish-cvd-01 (Android 17 / ACK 6.18 GKI)',
      '  Type "help" to see available commands, or click quick buttons below.',
      '=========================================================================',
    ],
  },
];

const PRESET_COMMANDS = [
  'adb devices',
  'adb root',
  'adb shell getenforce',
  'adb shell getprop ro.build.version.release',
  'adb shell service list',
  'adb shell dumpsys android.hardware.cabinsense.ICabinSense/default',
  'adb shell cat /dev/hello_kmod',
  'adb shell logcat -d -b events',
  'adb shell ps -A',
  'fastboot devices',
];

export default function TerminalSandbox() {
  const [inputVal, setInputVal] = useState('');
  const [history, setHistory] = useState(INITIAL_HISTORY);
  const [cmdHistory, setCmdHistory] = useState([]);
  const [historyIndex, setHistoryIndex] = useState(-1);
  const [isRoot, setIsRoot] = useState(false);
  const [selinuxEnforcing, setSelinuxEnforcing] = useState(true);
  const [properties, setProperties] = useState(DEFAULT_PROPERTIES);
  const [kmodReadCount, setKmodReadCount] = useState(0);

  const bottomRef = useRef(null);
  const inputRef = useRef(null);
  const hasInteractedRef = useRef(false);

  useEffect(() => {
    if (!hasInteractedRef.current) return;
    bottomRef.current?.scrollIntoView({behavior: 'smooth'});
  }, [history]);

  const executeCommand = (cmdText) => {
    const trimmed = cmdText.trim();
    if (!trimmed) return;
    hasInteractedRef.current = true;

    // Add to command history
    setCmdHistory((prev) => [...prev, trimmed]);
    setHistoryIndex(-1);

    const pipeSegments = trimmed.split(/\s*\|\s*/);
    const primaryCmd = pipeSegments[0];
    const parts = primaryCmd.split(/\s+/);
    const mainCmd = parts[0].toLowerCase();
    const args = parts.slice(1);

    let outputLines = [];

    if (mainCmd === 'clear' || mainCmd === 'cls') {
      setHistory([]);
      return;
    }

    if (mainCmd === 'help' || mainCmd === '?') {
      outputLines = [
        'Available Mock Commands:',
        '  adb devices                     - List connected Android targets',
        '  adb root                        - Restart adbd with root UID 0 permissions',
        '  adb shell getenforce            - Check SELinux status (Enforcing / Permissive)',
        '  adb shell setenforce <0|1>      - Switch SELinux enforcing state',
        '  adb shell getprop [key]         - Query system properties',
        '  adb shell setprop <key> <val>   - Set writable system property (ro.* denied)',
        '  adb shell service list          - List registered Binder & AIDL services',
        '  adb shell lshal                 - Show legacy HIDL services (empty on AIDL-only target)',
        '  adb shell ps -A                 - Display running userspace processes',
        '  adb shell cat /dev/hello_kmod   - Read from Phase 10 kernel module device node',
        '  adb shell cat /proc/version     - Display Linux GKI kernel version info',
        '  adb shell logcat -d [-b events] - Dump system/events log buffer',
        '  adb shell dumpsys <service>     - Inspect CabinSense HAL / VHAL / service state',
        '  adb shell dmesg                 - Print simulated kernel ring buffer',
        '  adb shell ls [path]             - List key Android directories',
        '  Pipes supported                 - e.g. ... | grep [-i] <text> | head -n <N> | wc -l',
        '  fastboot devices                - List devices in bootloader mode',
        '  fastboot getvar all             - Inspect illustrative bootloader / partition variables',
        '  clear                           - Clear the terminal screen',
      ];
    } else if (mainCmd === 'adb') {
      const sub = args[0];
      if (!sub) {
        outputLines = ['Usage: adb <devices|root|shell>. Type "help" for syntax.'];
      } else if (sub === 'devices') {
        outputLines = [
          'List of devices attached',
          'cuttlefish-cvd-01      device product:vsoc_x86_64 model:Cuttlefish_phone device:vsoc_x86_64 transport_id:1',
          'emulator-5554          device product:sdk_gphone64_x86_64 model:Android_SDK_built_for_x86_64 device:emulator64_x86_64 transport_id:2',
        ];
      } else if (sub === 'root') {
        setIsRoot(true);
        outputLines = [
          'restarting adbd as root',
          'adbd is now running as root (UID 0)',
        ];
      } else if (sub === 'shell') {
        const shellCmd = args[1];
        const shellArgs = args.slice(2);

        if (!shellCmd) {
          outputLines = ['Interactive adb shell session simulated. Type full "adb shell <command>".'];
        } else if (shellCmd === 'getenforce') {
          outputLines = [selinuxEnforcing ? 'Enforcing' : 'Permissive'];
        } else if (shellCmd === 'setenforce') {
          if (!isRoot) {
            outputLines = ['setenforce: Operation not permitted (run "adb root" first)'];
          } else {
            const val = shellArgs[0];
            if (val === '0' || val?.toLowerCase() === 'permissive') {
              setSelinuxEnforcing(false);
              outputLines = ['SELinux mode set to Permissive.'];
            } else if (val === '1' || val?.toLowerCase() === 'enforcing') {
              setSelinuxEnforcing(true);
              outputLines = ['SELinux mode set to Enforcing.'];
            } else {
              outputLines = ['Usage: adb shell setenforce [0|1]'];
            }
          }
        } else if (shellCmd === 'getprop') {
          const key = shellArgs[0];
          if (key) {
            outputLines = [
              Object.prototype.hasOwnProperty.call(properties, key) ? properties[key] : '',
            ];
          } else {
            outputLines = Object.entries(properties).map(([k, v]) => `[${k}]: [${v}]`);
          }
        } else if (shellCmd === 'setprop') {
          const key = shellArgs[0];
          const val = shellArgs.slice(1).join(' ');
          if (!key || !val) {
            outputLines = ['Usage: adb shell setprop <key> <value>'];
          } else if (key.startsWith('ro.')) {
            outputLines = [`Failed to set property '${key}' to '${val}': Read-only property.`];
          } else if (!isRoot && selinuxEnforcing && (key.startsWith('sys.') || key.startsWith('vendor.'))) {
            outputLines = [`Failed to set property '${key}' to '${val}': Permission denied (SELinux Enforcing; run "adb root" first).`];
          } else {
            setProperties((prev) => ({...prev, [key]: val}));
            outputLines = [`Property [${key}] set to [${val}]`];
          }
        } else if (shellCmd === 'service') {
          const action = shellArgs[0];
          if (action === 'list') {
            outputLines = [
              'Found 10 services:',
              '0\tandroid.hardware.automotive.vehicle.IVehicle/default: [android.hardware.automotive.vehicle.IVehicle]',
              '1\tandroid.hardware.cabinsense.ICabinSense/default: [android.hardware.cabinsense.ICabinSense]',
              '2\tcabinsense: [android.os.ICabinSenseManager]',
              '3\tactivity: [android.app.IActivityManager]',
              '4\tpackage: [android.content.pm.IPackageManager]',
              '5\tsurfaceflinger: [android.ui.ISurfaceComposer]',
              '6\tsensorservice: [android.gui.SensorServer]',
              '7\tpower: [android.os.IPowerManager]',
              '8\tinput: [android.hardware.input.IInputManager]',
              '9\twindow: [android.view.IWindowManager]',
            ];
          } else {
            outputLines = ['Usage: adb shell service list'];
          }
        } else if (shellCmd === 'lshal') {
          outputLines = [
            'Note: lshal inspects legacy HIDL (hwservicemanager) interfaces only.',
            'Modern AIDL HALs (ICabinSense/default, IVehicle/default) are listed by:',
            '  adb shell service list',
            '  adb shell dumpsys android.hardware.cabinsense.ICabinSense/default',
            '(0 legacy HIDL HALs declared on this Android 17 AIDL-only target.)',
          ];
        } else if (shellCmd === 'ps') {
          outputLines = [
            'USER           PID  PPID     VSZ    RSS WCHAN            ADDR S NAME',
            'root             1     0   22304   4320 0                   0 S init',
            'system         412     1   18420   3100 binder_thread_read  0 S android.hardware.health-service',
            'system         842     1   24512   4210 binder_thread_read  0 S android.hardware.cabinsense-service',
            'system        1002     1   12400   2100 hr_timer_nanosleep  0 S my_daemon',
            'root          1205     1 3918204 112340 poll_schedule       0 S zygote64',
            'system        1520  1205 4812392 284512 epoll_wait          0 S system_server',
            'system        1980  1205 3120440 162100 epoll_wait          0 S com.android.car',
          ];
        } else if (shellCmd === 'cat') {
          const targetPath = shellArgs[0];
          if (!targetPath) {
            outputLines = ['Usage: adb shell cat <path>'];
          } else if (targetPath === '/dev/hello_kmod') {
            if (selinuxEnforcing && !isRoot) {
              outputLines = [
                'cat: /dev/hello_kmod: Permission denied',
                '[SELinux Enforcing: avc: denied { read open } for comm="cat" name="hello_kmod" dev="tmpfs" scontext=u:r:shell:s0 tcontext=u:object_r:device:s0 tclass=chr_file permissive=0]',
                '(Tip: run "adb root", then optionally "adb shell setenforce 0", or add a real .te policy for the device node.)',
              ];
            } else {
              const nextCount = kmodReadCount + 1;
              setKmodReadCount(nextCount);
              outputLines = [
                `AOSP kmod alive! Read count: ${nextCount}`,
                '[Kernel Misc Device: minor dynamic node /dev/hello_kmod functioning]',
              ];
            }
          } else if (targetPath === '/proc/version') {
            outputLines = [
              'Linux version 6.18.0-android17-gki (toolchain Clang) #1 SMP PREEMPT UTC 2026',
            ];
          } else if (targetPath === '/proc/cmdline') {
            outputLines = [
              'console=ttyS0 androidboot.hardware=cutf_cvd androidboot.verifiedbootstate=green androidboot.slot_suffix=_a firmware_class.path=/vendor/firmware init=/init',
            ];
          } else {
            outputLines = [`cat: ${targetPath}: No such file or directory`];
          }
        } else if (shellCmd === 'dumpsys') {
          const svc = shellArgs.join(' ');
          if (!svc) {
            outputLines = [
              'Usage: adb shell dumpsys <service>',
              'Try: android.hardware.cabinsense.ICabinSense/default, android.hardware.automotive.vehicle.IVehicle/default, or cabinsense',
            ];
          } else if (svc.includes('cabinsense.ICabinSense')) {
            outputLines = [
              'CabinSense AIDL HAL',
              '  monitoring_enabled: true',
              '  alert_level:        2',
              '  active_callbacks:   1',
            ];
          } else if (svc.includes('IVehicle')) {
            outputLines = [
              'VehicleHal (FakeVehicleHardware)',
              '  0x21400101 (VENDOR_DRIVER_ALERT_LEVEL): int32Values=[2], areaId=0',
            ];
          } else if (svc === 'cabinsense' || svc.includes('cabinsense_service')) {
            outputLines = [
              'CabinSenseService (com.android.car / carservice_app, PID 1980)',
              '  hal_connected: true',
              '  vhal_subscribed: 0x21400101',
            ];
          } else {
            outputLines = [`Can't find service: ${svc}`];
          }
        } else if (shellCmd === 'dmesg') {
          outputLines = [
            '[    0.000000] Linux version 6.18.0-android17-gki (toolchain Clang)',
            '[    1.142010] init: starting service vendor.cabinsense-default',
            '[    1.488220] sensor_driver: Probing platform device: aosp_custom_sensor',
            '[    1.489004] hello_kmod: Registered /dev/hello_kmod (minor: 123)',
          ];
        } else if (shellCmd === 'ls') {
          const targetDir = shellArgs[0] || '/';
          if (targetDir === '/') {
            outputLines = ['apex  data  dev  odm  proc  product  sys  system  system_ext  vendor'];
          } else if (targetDir === '/vendor/bin/hw') {
            outputLines = ['android.hardware.automotive.vehicle-default-service  android.hardware.cabinsense-service'];
          } else if (targetDir === '/vendor/etc/automotive/vhalconfig') {
            outputLines = ['CabinSenseProperties.json  DefaultProperties.json'];
          } else if (targetDir === '/dev') {
            outputLines = ['binder  hello_kmod  hwbinder  null  vndbinder  zero'];
          } else {
            outputLines = [`ls: ${targetDir}: Not indexed in mock sandbox`];
          }
        } else if (shellCmd === 'logcat') {
          const bIdx = shellArgs.indexOf('-b');
          const buffer = bIdx >= 0 ? shellArgs[bIdx + 1] : null;
          const systemLines = [
            '--------- beginning of system',
            '09-27 05:42:01.102  1980  1980 I CarService: Starting CabinSenseService...',
            '09-27 05:42:01.105  1980  1980 I CabinSenseService: Subscribed to VENDOR_DRIVER_ALERT_LEVEL (0x21400101)',
            '09-27 05:42:01.120   842   842 I CabinSense: CabinSense AIDL HAL started: android.hardware.cabinsense.ICabinSense/default',
            '09-27 05:42:01.135  1002  1002 I my_daemon: my_daemon started (PID=1002)',
          ];
          const eventLines = [
            '--------- beginning of events',
            '09-27 05:42:02.001  1520  1530 I boot_progress_enable_screen: 2410',
          ];
          if (buffer === 'events') {
            outputLines = eventLines;
          } else if (buffer === 'system') {
            outputLines = systemLines;
          } else {
            outputLines = [...systemLines, ...eventLines];
          }
        } else {
          outputLines = [`${shellCmd}: command not found in simulated AOSP userspace`];
        }
      } else {
        outputLines = [`Unknown adb subcommand: ${sub}. Type "help" for syntax.`];
      }
    } else if (mainCmd === 'fastboot') {
      const sub = args[0];
      if (!sub) {
        outputLines = ['Usage: fastboot <devices|getvar all>. Type "help" for syntax.'];
      } else if (sub === 'devices') {
        outputLines = [
          'mock-device-0001        fastboot',
        ];
      } else if (sub === 'getvar') {
        const varName = args[1];
        if (!varName) {
          outputLines = ['Usage: fastboot getvar <all|variable>'];
        } else if (varName === 'all') {
          outputLines = [
            '(bootloader) version: 0.5',
            '(bootloader) version-bootloader: mock-bootloader-1.0',
            '(bootloader) product: vsoc_x86_64',
            '(bootloader) secure: yes',
            '(bootloader) unlocked: yes',
            '(bootloader) is-userspace: no',
            '(bootloader) current-slot: a',
            '(bootloader) slot-count: 2',
            '(bootloader) slot-successful:a: yes',
            '(bootloader) slot-unbootable:a: no',
            '(bootloader) partition-type:super: raw',
            'all: Done',
          ];
        } else {
          outputLines = [`(bootloader) ${varName}: (mock value)`, 'Finished. Total time: 0.002s'];
        }
      } else {
        outputLines = [`Unknown fastboot command: ${sub}`];
      }
    } else {
      outputLines = [`bash: ${mainCmd}: command not found. Type 'help' for available commands.`];
    }

    // Apply simple shell pipes (grep [-i], head -n N, wc -l)
    for (let i = 1; i < pipeSegments.length; i += 1) {
      const segParts = pipeSegments[i].trim().split(/\s+/);
      const pipeCmd = segParts[0];
      if (pipeCmd === 'grep') {
        const insensitive = segParts[1] === '-i';
        const rawTerm = (insensitive ? segParts.slice(2) : segParts.slice(1)).join(' ').replace(/^['"]|['"]$/g, '');
        if (rawTerm) {
          const needle = insensitive ? rawTerm.toLowerCase() : rawTerm;
          outputLines = outputLines.filter((line) =>
            (insensitive ? line.toLowerCase() : line).includes(needle),
          );
        }
      } else if (pipeCmd === 'head') {
        const nIdx = segParts.indexOf('-n');
        const count = nIdx >= 0 ? parseInt(segParts[nIdx + 1], 10) : 10;
        if (!Number.isNaN(count) && count >= 0) {
          outputLines = outputLines.slice(0, count);
        }
      } else if (pipeCmd === 'wc' && segParts[1] === '-l') {
        outputLines = [String(outputLines.length)];
      } else if (pipeCmd) {
        outputLines = [`pipe command not simulated: ${pipeCmd} (supported: grep, head -n, wc -l)`];
        break;
      }
    }

    setHistory((prev) => [
      ...prev,
      {type: 'cmd', text: trimmed, prompt: isRoot ? 'root@cuttlefish:#' : 'user@workstation:~$'},
      {type: 'output', text: outputLines},
    ]);
  };

  const handleSubmit = (e) => {
    e.preventDefault();
    if (!inputVal.trim()) return;
    executeCommand(inputVal);
    setInputVal('');
  };

  const handleKeyDown = (e) => {
    if (e.key === 'ArrowUp') {
      e.preventDefault();
      if (cmdHistory.length === 0) return;
      const nextIndex = historyIndex === -1 ? cmdHistory.length - 1 : Math.max(0, historyIndex - 1);
      setHistoryIndex(nextIndex);
      setInputVal(cmdHistory[nextIndex] || '');
    } else if (e.key === 'ArrowDown') {
      e.preventDefault();
      if (historyIndex === -1) return;
      const nextIndex = historyIndex + 1;
      if (nextIndex >= cmdHistory.length) {
        setHistoryIndex(-1);
        setInputVal('');
      } else {
        setHistoryIndex(nextIndex);
        setInputVal(cmdHistory[nextIndex]);
      }
    }
  };

  return (
    <div className={styles.terminalWrapper}>
      {/* Terminal Title Bar */}
      <div className={styles.terminalHeader}>
        <div className={styles.windowControls}>
          <span className={clsx(styles.dot, styles.dotRed)} />
          <span className={clsx(styles.dot, styles.dotYellow)} />
          <span className={clsx(styles.dot, styles.dotGreen)} />
        </div>
        <div className={styles.terminalTitle}>
          adb shell &mdash; cuttlefish-cvd-01 {isRoot ? '(root)' : '(shell)'}
        </div>
        <div className={styles.headerBadges}>
          <span className={clsx(styles.statusBadge, isRoot ? styles.badgeRoot : styles.badgeUser)}>
            {isRoot ? 'ROOT # ' : 'SHELL $ '}
          </span>
          <span className={clsx(styles.statusBadge, selinuxEnforcing ? styles.badgeEnforcing : styles.badgePermissive)}>
            SELinux: {selinuxEnforcing ? 'Enforcing' : 'Permissive'}
          </span>
        </div>
      </div>

      {/* Terminal Output Area */}
      <div
        className={styles.terminalBody}
        role="log"
        aria-live="polite"
        aria-label="Mock ADB terminal output"
        onClick={() => inputRef.current?.focus()}>
        {history.map((entry, idx) => {
          if (entry.type === 'banner') {
            return (
              <div key={idx} className={styles.bannerBlock}>
                {entry.text.map((line, lIdx) => (
                  <div key={lIdx} className={styles.bannerLine}>{line}</div>
                ))}
              </div>
            );
          }
          if (entry.type === 'cmd') {
            return (
              <div key={idx} className={styles.cmdLine}>
                <span className={styles.prompt}>{entry.prompt} </span>
                <span className={styles.cmdEntered}>{entry.text}</span>
              </div>
            );
          }
          return (
            <div key={idx} className={styles.outputBlock}>
              {entry.text.map((line, lIdx) => (
                <div key={lIdx} className={styles.outputLine}>{line}</div>
              ))}
            </div>
          );
        })}
        <div ref={bottomRef} />
      </div>

      {/* Command Input Form */}
      <form onSubmit={handleSubmit} className={styles.inputForm}>
        <span className={styles.prompt}>
          {isRoot ? 'root@cuttlefish:#' : 'user@workstation:~$'}
        </span>
        <input
          ref={inputRef}
          type="text"
          value={inputVal}
          onChange={(e) => setInputVal(e.target.value)}
          onKeyDown={handleKeyDown}
          className={styles.terminalInput}
          aria-label="ADB or Fastboot command input"
          spellCheck={false}
          autoComplete="off"
          placeholder="Type an adb / fastboot command..."
        />
      </form>

      {/* Quick Action Pills */}
      <div className={styles.quickCommands}>
        <span className={styles.quickLabel}>Quick Run:</span>
        <div className={styles.pillsList}>
          {PRESET_COMMANDS.map((cmd) => (
            <button
              key={cmd}
              type="button"
              className={styles.pill}
              onClick={() => executeCommand(cmd)}>
              {cmd}
            </button>
          ))}
          <button
            type="button"
            className={clsx(styles.pill, styles.pillClear)}
            onClick={() => setHistory([])}>
            clear
          </button>
        </div>
      </div>
    </div>
  );
}
