import React, {useState} from 'react';
import clsx from 'clsx';
import styles from './styles.module.css';

/**
 * Interactive step-by-step flow walkthrough across AOSP/AAOS layers.
 *
 * Props:
 *   title: string
 *   steps: Array<{ label: string, layer: string, payload?: string, explanation: string }>
 */
export function FlowStepper({title = 'Interactive Flow Walkthrough', steps = []}) {
  const [index, setIndex] = useState(0);

  if (!Array.isArray(steps) || steps.length === 0) {
    return null;
  }

  const safeIndex = Math.min(Math.max(index, 0), steps.length - 1);
  const current = steps[safeIndex];

  return (
    <div className={styles.stepper} role="region" aria-label={title}>
      <div className={styles.header}>
        <strong className={styles.title}>{title}</strong>
        <span className={styles.counter}>
          Step {safeIndex + 1} of {steps.length}
        </span>
      </div>

      <ol className={styles.rail}>
        {steps.map((step, i) => (
          <li key={i} className={styles.railItem}>
            <button
              type="button"
              className={clsx(
                styles.stepChip,
                i === safeIndex && styles.stepChipActive,
                i < safeIndex && styles.stepChipDone,
              )}
              onClick={() => setIndex(i)}
              aria-current={i === safeIndex ? 'step' : undefined}>
              <span className={styles.stepNum}>{i + 1}</span>
              <span className={styles.stepLabel}>{step.label}</span>
            </button>
          </li>
        ))}
      </ol>

      <div className={styles.card}>
        <div className={styles.metaRow}>
          <span className={styles.layerBadge}>{current.layer}</span>
          {current.payload ? (
            <code className={styles.payload}>{current.payload}</code>
          ) : null}
        </div>
        <p className={styles.explanation}>{current.explanation}</p>
      </div>

      <div className={styles.controls}>
        <button
          type="button"
          className="button button--secondary button--sm"
          onClick={() => setIndex((prev) => Math.max(0, prev - 1))}
          disabled={safeIndex === 0}>
          ← Prev
        </button>
        <button
          type="button"
          className="button button--primary button--sm"
          onClick={() => setIndex((prev) => Math.min(steps.length - 1, prev + 1))}
          disabled={safeIndex === steps.length - 1}>
          Next →
        </button>
      </div>
    </div>
  );
}

export default FlowStepper;
