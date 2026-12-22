import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {loadCompetencyMap} from '../data/load-competency-map.mjs';
import {GLOSSARY, findGlossaryTerm} from '../data/glossary-terms.mjs';
import {
  EMPTY_STATE,
  isPlainObject,
  normalizeState,
  validateImportedProgress,
} from '../src/components/Progress/progressValidation.mjs';

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const siteRoot = path.resolve(__dirname, '..');

test('isPlainObject rejects primitives, null, and arrays', () => {
  assert.equal(isPlainObject({}), true);
  assert.equal(isPlainObject(null), false);
  assert.equal(isPlainObject([]), false);
  assert.equal(isPlainObject('str'), false);
  assert.equal(isPlainObject(42), false);
});

test('validateImportedProgress rejects malformed payloads including empty object', () => {
  assert.throws(() => validateImportedProgress(null), /JSON object/);
  assert.throws(() => validateImportedProgress([]), /JSON object/);
  assert.throws(() => validateImportedProgress({}), /xp/);
  assert.throws(() => validateImportedProgress({version: 9, xp: 10, completed: {}}), /version/);
  assert.throws(() => validateImportedProgress({xp: -5, completed: {}}), /xp/);
  assert.throws(() => validateImportedProgress({xp: Number.NaN, completed: {}}), /xp/);
  assert.throws(() => validateImportedProgress({xp: 1e308, completed: {}}), /xp/);
  assert.throws(() => validateImportedProgress({xp: 12.5, completed: {}}), /xp/);
  assert.throws(() => validateImportedProgress({xp: 100, completed: []}), /completed/);
  assert.throws(() => validateImportedProgress({xp: 100, completed: {'phase-0': 'yes'}}), /phase-0/);
  assert.throws(() => validateImportedProgress({xp: 100, completed: {'': true}}), /completed/);
  assert.throws(() => validateImportedProgress({xp: 100, completed: {'   ': true}}), /completed/);
  assert.throws(() => validateImportedProgress({xp: 100, completed: {constructor: true}}), /constructor/);
});

test('validateImportedProgress accepts valid v1 and v2 payloads', () => {
  assert.doesNotThrow(() =>
    validateImportedProgress({version: 1, xp: 250, completed: {'phase-0': true}}),
  );
  assert.doesNotThrow(() =>
    validateImportedProgress({version: 2, xp: 500, completed: {'phase-0': true, 'phase-1': false}}),
  );
});

test('normalizeState floors valid xp, keeps only true entries, and handles invalid input', () => {
  assert.deepEqual(normalizeState(null), EMPTY_STATE);
  assert.deepEqual(
    normalizeState({xp: 125.9, completed: {'phase-0': true, 'phase-1': false, bad: 'true', '   ': true, constructor: true}}),
    {version: 2, xp: 125, completed: {'phase-0': true}},
  );
  assert.deepEqual(normalizeState({xp: 1e308, completed: {}}), EMPTY_STATE);
});

test('competency map schema loads cleanly with expected counts', () => {
  const map = loadCompetencyMap();
  assert.equal(map.stats.phaseCount, 19);
  assert.equal(map.stats.competencyCount, 23);
  assert.equal(map.stats.idCount, 42);
});

test('shared glossary has 60 unique terms, lookup helper works, and docs match', () => {
  const unique = new Set(GLOSSARY.map((g) => g.term));
  assert.equal(GLOSSARY.length, 60);
  assert.equal(unique.size, 60);

  for (const id of ['vintf', 'vhal', 'carservice', 'carpropertymanager', 'rro', 'scalable-ui', 'raii', 'smart-pointer', 'mutex', 'condition-variable', 'deathrecipient', 'javavm', 'jnienv', 'aparcel', 'treble', 'distractionoptimized']) {
    assert.ok(findGlossaryTerm(id), `Expected glossary entry for "${id}"`);
  }
  assert.equal(findGlossaryTerm('nonexistent-term-xyz'), null);

  const introSrc = fs.readFileSync(path.join(siteRoot, 'docs/intro.md'), 'utf8');
  const readmeSrc = fs.readFileSync(path.resolve(siteRoot, '..', 'README.md'), 'utf8');

  assert.match(introSrc, /\b60 Android, AAOS, Modern C\+\+, kernel, and build system terms\b/);
  assert.match(readmeSrc, /\b60 core terms\b/);
  assert.match(readmeSrc, /\b60 glossary terms\b/);
  assert.match(readmeSrc, /\b19 curriculum units\b/);
  assert.match(introSrc, /\b23 competencies\b/);
});
