import React, {useEffect, useRef, useState} from 'react';
import clsx from 'clsx';
import styles from './styles.module.css';

/**
 * TestRunner (plan section 8.3 - "RunnableTab").
 *
 * Contract from the plan: TestRunner = ({cmd, expect}) => <RunnableTab/>.
 *
 * HONESTY RULE: a browser cannot execute gcc, atest, kselftest, or AOSP
 * builds. So this component NEVER claims to run native commands. It shows:
 *   - Command tab: the exact command, with a Copy button.
 *   - Expected output tab: what a correct run produces.
 *
 * For the rare case of a purely browser-runnable snippet (plain JavaScript),
 * pass `runnableJs`. Only then is a real "Run" button offered, and it executes
 * directly in the page JS context inside a try/catch (not an isolated sandbox).
 */
export function TestRunner({
  cmd,
  commands,
  expect,
  title = 'Test',
  runnableJs,
  lang = 'bash',
}) {
  const [tab, setTab] = useState('cmd');
  const [copiedKey, setCopiedKey] = useState(null);
  const [runOutput, setRunOutput] = useState(null);
  const copyTimerRef = useRef(null);

  useEffect(() => {
    return () => {
      if (copyTimerRef.current) clearTimeout(copyTimerRef.current);
    };
  }, []);

  const normalizedCommands = Array.isArray(commands) && commands.length > 0
    ? commands.map((entry, idx) =>
        typeof entry === 'string'
          ? {key: `cmd-${idx}`, label: null, cmd: entry}
          : {key: `cmd-${idx}`, label: entry.label || null, cmd: entry.cmd}
      )
    : null;

  const copyText = async (text, key) => {
    try {
      await navigator.clipboard.writeText(text);
      setCopiedKey(key);
      if (copyTimerRef.current) clearTimeout(copyTimerRef.current);
      copyTimerRef.current = setTimeout(() => setCopiedKey(null), 1500);
    } catch {
      setCopiedKey(null);
    }
  };

  const runJs = () => {
    const lines = [];
    const fakeConsole = {
      log: (...a) => lines.push(a.join(' ')),
      error: (...a) => lines.push('ERROR: ' + a.join(' ')),
    };
    try {
      // eslint-disable-next-line no-new-func
      const fn = new Function('console', runnableJs);
      const result = fn(fakeConsole);
      if (result !== undefined) lines.push(String(result));
      setRunOutput(lines.join('\n') || '(no output)');
    } catch (err) {
      setRunOutput('Error: ' + err.message);
    }
  };

  return (
    <div className={styles.runner}>
      <div className={styles.tabs} role="tablist" aria-label={title}>
        <button
          type="button"
          role="tab"
          aria-selected={tab === 'cmd'}
          className={clsx(styles.tab, tab === 'cmd' && styles.tabActive)}
          onClick={() => setTab('cmd')}>
          Command{normalizedCommands && normalizedCommands.length > 1 ? 's' : ''}
        </button>
        <button
          type="button"
          role="tab"
          aria-selected={tab === 'out'}
          className={clsx(styles.tab, tab === 'out' && styles.tabActive)}
          onClick={() => setTab('out')}>
          Expected output
        </button>
      </div>

      {tab === 'cmd' ? (
        <div className={styles.pane} role="tabpanel">
          {normalizedCommands ? (
            <>
              <div className={styles.head}>
                <span className={styles.title}>{title}</span>
              </div>
              <div className={styles.cmdList}>
                {normalizedCommands.map((item) => (
                  <div key={item.key} className={styles.cmdItem}>
                    <div className={styles.cmdItemHead}>
                      <span className={styles.cmdLabel}>
                        {item.label || `Step ${item.key.split('-')[1] * 1 + 1}`}
                      </span>
                      <button
                        type="button"
                        className="button button--secondary button--sm"
                        onClick={() => copyText(item.cmd, item.key)}>
                        {copiedKey === item.key ? 'Copied' : 'Copy'}
                      </button>
                    </div>
                    <pre className={styles.pre}>
                      <code>{item.cmd}</code>
                    </pre>
                  </div>
                ))}
              </div>
            </>
          ) : (
            <>
              <div className={styles.head}>
                <span className={styles.title}>{title}</span>
                <button
                  type="button"
                  className="button button--secondary button--sm"
                  onClick={() => copyText(cmd, 'single')}>
                  {copiedKey === 'single' ? 'Copied' : 'Copy'}
                </button>
              </div>
              <pre className={styles.pre}>
                <code>{cmd}</code>
              </pre>
            </>
          )}
          {runnableJs ? (
            <div className={styles.runRow}>
              <button
                type="button"
                className="button button--primary button--sm"
                onClick={runJs}>
                Run (JavaScript)
              </button>
              <span className={styles.runNote}>
                Runs trusted author snippet directly in this page&apos;s JavaScript context (not isolated).
              </span>
            </div>
          ) : (
            <p className={styles.note}>
              Native command ({lang}). Run it on your machine; this page does not
              execute it.
            </p>
          )}
        </div>
      ) : (
        <div className={styles.pane} role="tabpanel">
          <pre className={styles.pre}>
            <code>{expect}</code>
          </pre>
        </div>
      )}

      {runOutput !== null ? (
        <div className={styles.pane}>
          <div className={styles.head}>
            <span className={styles.title}>Your run output</span>
          </div>
          <pre className={styles.pre}>
            <code>{runOutput}</code>
          </pre>
        </div>
      ) : null}
    </div>
  );
}
