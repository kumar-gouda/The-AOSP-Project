// Node-side loader for the competency map (single source of truth).
//
// Runs at BUILD TIME in Node (imported by docusaurus.config.js), never in the
// browser. Reads and validates data/competency-map.yaml, returning a plain
// JSON-serializable object exposed via `customFields.competencyMap`.

import {existsSync, readFileSync} from 'node:fs';
import {fileURLToPath} from 'node:url';
import {dirname, join} from 'node:path';
import {load as parseYaml} from 'js-yaml';

const here = dirname(fileURLToPath(import.meta.url));
const MAP_PATH = join(here, 'competency-map.yaml');
const DOCS_DIR = join(here, '..', 'docs');
const REPO_ROOT = join(here, '..', '..');

/** Read + parse + validate. Throws Error on any structural problem. */
export function loadCompetencyMap() {
  const raw = readFileSync(MAP_PATH, 'utf8');
  const doc = parseYaml(raw);

  if (!doc || typeof doc !== 'object') {
    throw new Error('competency-map.yaml did not parse to an object.');
  }
  if (!Array.isArray(doc.phases) || doc.phases.length === 0) {
    throw new Error('competency-map.yaml has no phases array.');
  }
  if (!Array.isArray(doc.tiers) || doc.tiers.length === 0) {
    throw new Error('competency-map.yaml has no tiers array.');
  }
  if (!Array.isArray(doc.tracks) || doc.tracks.length === 0) {
    throw new Error('competency-map.yaml has no tracks array.');
  }

  const seen = new Set();
  const errors = [];
  let competencyCount = 0;

  for (const phase of doc.phases) {
    if (!phase.id) errors.push('a phase is missing an id');
    if (seen.has(phase.id)) errors.push(`duplicate id: ${phase.id}`);
    seen.add(phase.id);

    if (!doc.tracks.includes(phase.track)) {
      errors.push(`phase ${phase.id} has invalid track "${phase.track}"`);
    }
    if (typeof phase.docId !== 'string' || phase.docId.length === 0) {
      errors.push(`phase ${phase.id} is missing a docId`);
    } else if (
      !existsSync(join(DOCS_DIR, `${phase.docId}.mdx`)) &&
      !existsSync(join(DOCS_DIR, `${phase.docId}.md`))
    ) {
      errors.push(`phase ${phase.id} docId "${phase.docId}" has no matching file in docs/`);
    }
    if (typeof phase.hours !== 'number' || phase.hours <= 0) {
      errors.push(`phase ${phase.id} has invalid hours "${phase.hours}"`);
    }
    if (typeof phase.xp !== 'number' || phase.xp <= 0) {
      errors.push(`phase ${phase.id} has invalid xp "${phase.xp}"`);
    }

    if (!Array.isArray(phase.competencies) || phase.competencies.length === 0) {
      errors.push(`phase ${phase.id} has no competencies`);
      continue;
    }
    for (const c of phase.competencies) {
      competencyCount += 1;
      if (!c.id) errors.push(`phase ${phase.id} has a competency missing an id`);
      if (seen.has(c.id)) errors.push(`duplicate id: ${c.id}`);
      seen.add(c.id);
      if (!doc.tiers.includes(c.tier)) {
        errors.push(`competency ${c.id} has invalid tier "${c.tier}"`);
      }
      if (c.track !== undefined && !doc.tracks.includes(c.track)) {
        errors.push(`competency ${c.id} has invalid track "${c.track}"`);
      }
      if (typeof c.artifact !== 'string' || !c.artifact.startsWith('labs/')) {
        errors.push(`competency ${c.id} artifact must start with "labs/"`);
      } else if (!existsSync(join(REPO_ROOT, c.artifact))) {
        errors.push(`competency ${c.id} artifact "${c.artifact}" does not exist on disk`);
      }
    }
  }

  if (errors.length > 0) {
    throw new Error(`competency-map.yaml validation failed:\n- ${errors.join('\n- ')}`);
  }

  return {
    version: doc.version,
    verifiedAgainst: doc.verifiedAgainst,
    tiers: doc.tiers,
    tracks: doc.tracks,
    phases: doc.phases,
    stats: {
      phaseCount: doc.phases.length,
      competencyCount,
      idCount: seen.size,
    },
  };
}
