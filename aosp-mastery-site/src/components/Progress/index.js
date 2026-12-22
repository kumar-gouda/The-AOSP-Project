import React, {useCallback, useEffect, useMemo, useState} from 'react';
import clsx from 'clsx';
import styles from './styles.module.css';

/**
 * Client-side progress tracking (offline-first, SSR-safe, live-synced).
 *
 * - Persists to localStorage under aosp-mastery:progress:v2 (auto-migrates v1).
 * - Dispatches a same-tab custom event AND listens to window `storage` events
 *   so NavbarProgress, Roadmap, CompleteButton, and ProgressPanel stay in sync
 *   without needing a full page reload or root Theme wrapper swizzle.
 */

const STORAGE_KEY = 'aosp-mastery:progress:v2';
const LEGACY_STORAGE_KEY_V1 = 'aosp-mastery:progress:v1';
const PROGRESS_EVENT = 'aosp-mastery:progress-updated';

const EMPTY_STATE = {version: 2, xp: 0, completed: {}};

function isPlainObject(value) {
  return value !== null && typeof value === 'object' && !Array.isArray(value);
}

function normalizeState(parsed) {
  if (!isPlainObject(parsed)) return EMPTY_STATE;
  const xp =
    typeof parsed.xp === 'number' && Number.isFinite(parsed.xp) && parsed.xp >= 0
      ? Math.floor(parsed.xp)
      : 0;
  const completed = {};
  if (isPlainObject(parsed.completed)) {
    for (const [k, v] of Object.entries(parsed.completed)) {
      if (v === true) {
        completed[k] = true;
      }
    }
  }
  return {version: 2, xp, completed};
}

function validateImportedProgress(parsed) {
  if (!isPlainObject(parsed)) {
    throw new Error('Expected a JSON object representing exported progress.');
  }
  if (parsed.version !== undefined && parsed.version !== 1 && parsed.version !== 2) {
    throw new Error('Unsupported progress file version (expected 1 or 2).');
  }
  if (
    typeof parsed.xp !== 'number' ||
    !Number.isFinite(parsed.xp) ||
    parsed.xp < 0
  ) {
    throw new Error('Missing or invalid "xp" field (expected a non-negative number).');
  }
  if (!isPlainObject(parsed.completed)) {
    throw new Error('Missing or invalid "completed" field (expected an object).');
  }
  for (const [unitId, done] of Object.entries(parsed.completed)) {
    if (typeof unitId !== 'string' || !unitId || typeof done !== 'boolean') {
      throw new Error(`Invalid entry in "completed" for "${unitId}".`);
    }
  }
}

function readState() {
  if (typeof window === 'undefined') return EMPTY_STATE;
  try {
    const raw = window.localStorage.getItem(STORAGE_KEY);
    if (raw) {
      return normalizeState(JSON.parse(raw));
    }
    // One-time non-destructive migration from v1 storage key.
    const legacyRaw = window.localStorage.getItem(LEGACY_STORAGE_KEY_V1);
    if (legacyRaw) {
      const migrated = normalizeState(JSON.parse(legacyRaw));
      writeState(migrated);
      return migrated;
    }
    return EMPTY_STATE;
  } catch {
    return EMPTY_STATE;
  }
}

function writeState(state, broadcast = false) {
  if (typeof window === 'undefined') return;
  try {
    window.localStorage.setItem(STORAGE_KEY, JSON.stringify(state));
    if (broadcast) {
      window.dispatchEvent(new CustomEvent(PROGRESS_EVENT, {detail: state}));
    }
  } catch {
    /* storage full or blocked — fail silently, keep UI working */
  }
}

export function useProgress() {
  const [state, setState] = useState(EMPTY_STATE);
  const [mounted, setMounted] = useState(false);

  useEffect(() => {
    setState(readState());
    setMounted(true);

    const onLocalUpdate = (event) => {
      if (event && event.detail) {
        setState(normalizeState(event.detail));
      } else {
        setState(readState());
      }
    };
    const onStorage = (event) => {
      if (event.key === STORAGE_KEY || event.key === null) {
        setState(readState());
      }
    };

    window.addEventListener(PROGRESS_EVENT, onLocalUpdate);
    window.addEventListener('storage', onStorage);
    return () => {
      window.removeEventListener(PROGRESS_EVENT, onLocalUpdate);
      window.removeEventListener('storage', onStorage);
    };
  }, []);

  const persist = useCallback((next) => {
    setState(next);
    writeState(next, true);
  }, []);

  const completeUnit = useCallback(
    (unitId, xp = 40) => {
      const prev = readState();
      if (prev.completed[unitId]) return;
      const next = {
        ...prev,
        xp: prev.xp + xp,
        completed: {...prev.completed, [unitId]: true},
      };
      persist(next);
    },
    [persist],
  );

  const reset = useCallback(() => persist(EMPTY_STATE), [persist]);

  const exportJson = useCallback(() => JSON.stringify(state, null, 2), [state]);

  const importJson = useCallback(
    (text) => {
      const parsed = JSON.parse(text);
      validateImportedProgress(parsed);
      const next = normalizeState(parsed);
      persist(next);
      return next;
    },
    [persist],
  );

  return {state, mounted, completeUnit, reset, exportJson, importJson};
}

/** A button that marks a unit complete and awards XP. */
export function CompleteButton({unitId, xp = 40, label = 'Mark unit complete'}) {
  const {state, mounted, completeUnit} = useProgress();
  const done = mounted && !!state.completed[unitId];
  return (
    <button
      type="button"
      className={clsx('button button--primary', styles.completeButton)}
      disabled={done || !mounted}
      onClick={() => completeUnit(unitId, xp)}>
      {done ? 'Completed' : label}
    </button>
  );
}

/** A compact progress panel: XP, count, export/import/reset. */
export function ProgressPanel() {
  const {state, mounted, reset, exportJson, importJson} = useProgress();
  const [message, setMessage] = useState('');
  const count = useMemo(
    () => Object.keys(state.completed).length,
    [state.completed],
  );

  const onExport = () => {
    const blob = new Blob([exportJson()], {type: 'application/json'});
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = 'aosp-mastery-progress.json';
    a.click();
    URL.revokeObjectURL(url);
    setMessage('Exported aosp-mastery-progress.json');
  };

  const onImport = (event) => {
    const file = event.target.files && event.target.files[0];
    if (!file) return;
    const reader = new FileReader();
    reader.onload = () => {
      try {
        importJson(String(reader.result));
        setMessage('Progress imported.');
      } catch (err) {
        setMessage(`Import failed: ${err.message}`);
      }
    };
    reader.readAsText(file);
  };

  return (
    <div className={clsx(styles.panel)}>
      <div className={styles.stats}>
        <span className={styles.stat}>
          <strong>{mounted ? state.xp : '—'}</strong> XP
        </span>
        <span className={styles.stat}>
          <strong>{mounted ? count : '—'}</strong> units complete
        </span>
      </div>
      <div className={styles.actions}>
        <button
          type="button"
          className="button button--secondary button--sm"
          onClick={onExport}
          disabled={!mounted}>
          Export JSON
        </button>
        <label className="button button--secondary button--sm">
          Import JSON
          <input
            type="file"
            accept="application/json,.json"
            onChange={onImport}
            hidden
          />
        </label>
        <button
          type="button"
          className="button button--secondary button--sm"
          onClick={() => {
            reset();
            setMessage('Progress reset.');
          }}
          disabled={!mounted}>
          Reset
        </button>
      </div>
      {message ? <p className={styles.message}>{message}</p> : null}
    </div>
  );
}
