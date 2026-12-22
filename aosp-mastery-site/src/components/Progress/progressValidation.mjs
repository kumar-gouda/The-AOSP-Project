export const EMPTY_STATE = {version: 2, xp: 0, completed: {}};

export function isPlainObject(value) {
  return value !== null && typeof value === 'object' && !Array.isArray(value);
}

export function normalizeState(parsed) {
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

export function validateImportedProgress(parsed) {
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
