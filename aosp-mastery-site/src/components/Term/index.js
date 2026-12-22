import React, {useId, useState} from 'react';
import Link from '@docusaurus/Link';
import {findGlossaryTerm} from '../../../data/glossary-terms.mjs';
import styles from './styles.module.css';

/**
 * Inline glossary popover backed by data/glossary-terms.mjs.
 * Shows a 1-sentence plain-English definition on hover, focus, or click/tap,
 * with a direct link to /docs/glossary.
 *
 * Usage: <Term id="vintf">VINTF</Term>
 */
export function Term({id, children}) {
  const [open, setOpen] = useState(false);
  const tooltipId = useId();
  const entry = findGlossaryTerm(id);

  if (!entry) {
    return <span className={styles.termFallback}>{children || id}</span>;
  }

  return (
    <span
      className={styles.termWrap}
      onMouseEnter={() => setOpen(true)}
      onMouseLeave={() => setOpen(false)}
      onKeyDown={(e) => {
        if (e.key === 'Escape') setOpen(false);
      }}
      onBlur={(e) => {
        if (!e.currentTarget.contains(e.relatedTarget)) {
          setOpen(false);
        }
      }}>
      <button
        type="button"
        className={styles.termButton}
        aria-expanded={open}
        aria-describedby={open ? tooltipId : undefined}
        onClick={() => setOpen((prev) => !prev)}
        onFocus={() => setOpen(true)}>
        {children || entry.term}
      </button>
      {open ? (
        <span id={tooltipId} role="tooltip" className={styles.tooltip}>
          <strong className={styles.tooltipTitle}>
            {entry.term}
            {entry.full ? ` — ${entry.full}` : ''}
          </strong>
          <span className={styles.tooltipBody}>{entry.simpleDef || entry.def}</span>
          <Link to="/docs/glossary" className={styles.tooltipLink}>
            Open full glossary →
          </Link>
        </span>
      ) : null}
    </span>
  );
}

export default Term;
