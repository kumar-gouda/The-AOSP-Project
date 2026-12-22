import React, {useMemo} from 'react';
import Link from '@docusaurus/Link';
import useDocusaurusContext from '@docusaurus/useDocusaurusContext';
import {useProgress} from '@site/src/components/Progress';
import styles from './styles.module.css';

export default function NavbarProgress() {
  const {siteConfig} = useDocusaurusContext();
  const {state, mounted} = useProgress();

  const {totalPhases, validDocIds} = useMemo(() => {
    const phases = siteConfig.customFields?.competencyMap?.phases ?? [];
    return {
      totalPhases: phases.length || 19,
      validDocIds: new Set(phases.map((p) => p.docId)),
    };
  }, [siteConfig.customFields]);

  const count = useMemo(() => {
    if (!mounted || !state.completed) return 0;
    return Object.keys(state.completed).filter((id) => validDocIds.has(id)).length;
  }, [state.completed, mounted, validDocIds]);

  const xp = mounted ? state.xp : 0;

  return (
    <div className={styles.container}>
      <Link to="/roadmap" className={styles.badge} title="View Curriculum Roadmap">
        <span className={styles.trophy}>🏆</span>
        <span className={styles.xpText}>{xp} XP</span>
        <span className={styles.divider}>·</span>
        <span className={styles.countText}>{count}/{totalPhases}</span>
      </Link>
    </div>
  );
}
