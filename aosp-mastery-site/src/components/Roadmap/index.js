import React, {useMemo, useState} from 'react';
import clsx from 'clsx';
import Link from '@docusaurus/Link';
import useDocusaurusContext from '@docusaurus/useDocusaurusContext';
import {useProgress} from '@site/src/components/Progress';
import styles from './styles.module.css';

const TRACK_FILTERS = [
  {key: 'all', label: 'All Tracks'},
  {key: 'core', label: 'Core Only'},
  {key: 'framework', label: 'Core + Track A (Framework)'},
  {key: 'hmi', label: 'Core + Track B (HMI)'},
  {key: 'bsp', label: 'Core + Track C (BSP/Kernel)'},
  {key: 'integration', label: 'Core + Track E (Hardening)'},
];

const TRACK_LABELS = {
  core: 'Core',
  framework: 'Track A · Framework',
  hmi: 'Track B · HMI',
  bsp: 'Track C · BSP/Kernel',
  multimedia: 'Track D · Audio',
  integration: 'Track E · Hardening',
  elective: 'Elective',
};

const TIER_CLASSES = {
  Recruit: styles.tierRecruit,
  Builder: styles.tierBuilder,
  Engineer: styles.tierEngineer,
  Architect: styles.tierArchitect,
  Master: styles.tierMaster,
};

function highestTier(competencies) {
  const order = ['Recruit', 'Builder', 'Engineer', 'Architect', 'Master'];
  return competencies.reduce((best, c) => {
    return order.indexOf(c.tier) > order.indexOf(best) ? c.tier : best;
  }, competencies[0]?.tier || 'Recruit');
}

export default function Roadmap() {
  const {siteConfig} = useDocusaurusContext();
  const {state, mounted} = useProgress();
  const [selectedTrack, setSelectedTrack] = useState('all');

  const allPhases = useMemo(() => {
    const map = siteConfig.customFields.competencyMap;
    return map.phases.map((phase) => ({
      id: phase.docId,
      num: /^[A-Z]+$/.test(String(phase.spinePhase))
        ? `Track ${phase.spinePhase}`
        : `Phase ${phase.spinePhase}`,
      title: phase.title,
      subtitle: phase.subtitle || phase.title,
      track: phase.track,
      tier: highestTier(phase.competencies),
      hours: phase.hours,
      difficulty: phase.difficulty || 'Intermediate',
      artifact: [...new Set(phase.competencies.map((c) => c.artifact))].join(' & '),
      link: `/docs/${phase.docId}`,
      xp: phase.xp,
    }));
  }, [siteConfig.customFields.competencyMap]);

  const visiblePhases = useMemo(() => {
    if (selectedTrack === 'all') return allPhases;
    if (selectedTrack === 'core') return allPhases.filter((p) => p.track === 'core');
    return allPhases.filter((p) => p.track === 'core' || p.track === selectedTrack);
  }, [allPhases, selectedTrack]);

  const completedCount = useMemo(() => {
    if (!mounted) return 0;
    return visiblePhases.filter((p) => !!state.completed[p.id]).length;
  }, [visiblePhases, state.completed, mounted]);

  const totalXP = useMemo(
    () => visiblePhases.reduce((sum, p) => sum + p.xp, 0),
    [visiblePhases],
  );
  const currentXP = mounted
    ? visiblePhases.reduce((sum, p) => sum + (state.completed[p.id] ? p.xp : 0), 0)
    : 0;
  const percentComplete = visiblePhases.length > 0
    ? Math.min(100, Math.round((completedCount / visiblePhases.length) * 100))
    : 0;

  return (
    <div className={styles.roadmapWrapper}>
      <div className={styles.filterBar} role="group" aria-label="Track filter">
        {TRACK_FILTERS.map((f) => (
          <button
            key={f.key}
            type="button"
            aria-pressed={selectedTrack === f.key}
            className={clsx(
              'button button--sm',
              selectedTrack === f.key ? 'button--primary' : 'button--secondary',
            )}
            onClick={() => setSelectedTrack(f.key)}>
            {f.label}
          </button>
        ))}
      </div>

      <header className={styles.overviewBar}>
        <div className={styles.metric}>
          <span className={styles.metricLabel}>Track Progress</span>
          <span className={styles.metricValue}>
            {completedCount} <span className={styles.metricSub}>/ {visiblePhases.length} phases</span>
          </span>
        </div>
        <div className={styles.metric}>
          <span className={styles.metricLabel}>Track Experience</span>
          <span className={styles.metricValue}>
            {currentXP.toLocaleString()} <span className={styles.metricSub}>/ {totalXP.toLocaleString()} XP</span>
          </span>
        </div>
        <div className={styles.progressContainer}>
          <div className={styles.progressTrack}>
            <div
              className={styles.progressBar}
              style={{width: `${percentComplete}%`}}
              role="progressbar"
              aria-valuenow={percentComplete}
              aria-valuemin="0"
              aria-valuemax="100"
            />
          </div>
          <span className={styles.progressPercent}>{percentComplete}% completed</span>
        </div>
      </header>

      <div className={styles.timeline}>
        {visiblePhases.map((phase, idx) => {
          const isDone = mounted && !!state.completed[phase.id];
          return (
            <div
              key={phase.id}
              className={clsx(styles.nodeCard, isDone && styles.nodeCardCompleted)}
            >
              <div className={styles.railCol}>
                <div className={clsx(styles.circleMarker, isDone && styles.circleCompleted)}>
                  {isDone ? '✓' : idx + 1}
                </div>
                {idx < visiblePhases.length - 1 && <div className={styles.connectorLine} />}
              </div>

              <div className={styles.cardContent}>
                <div className={styles.cardHeader}>
                  <div className={styles.titleRow}>
                    <span className={styles.phaseNum}>{phase.num}</span>
                    <h3 className={styles.phaseTitle}>{phase.title}</h3>
                  </div>
                  <div className={styles.badgeRow}>
                    <span className={styles.trackPill}>
                      {TRACK_LABELS[phase.track] || phase.track}
                    </span>
                    <span className={clsx(styles.tierPill, TIER_CLASSES[phase.tier])}>
                      {phase.tier}
                    </span>
                    <span className={styles.timePill}>⏱️ ~{phase.hours}h</span>
                    <span className={styles.xpPill}>+{phase.xp} XP</span>
                  </div>
                </div>

                <p className={styles.subtitle}>{phase.subtitle}</p>

                <div className={styles.metaRow}>
                  <span className={styles.artifactLabel}>
                    Artifact: <code>{phase.artifact}</code>
                  </span>
                  <Link
                    to={phase.link}
                    className={clsx('button button--sm', isDone ? 'button--outline button--secondary' : 'button--primary')}
                  >
                    {isDone ? 'Review Phase' : 'Start Mission →'}
                  </Link>
                </div>
              </div>
            </div>
          );
        })}
      </div>
    </div>
  );
}
