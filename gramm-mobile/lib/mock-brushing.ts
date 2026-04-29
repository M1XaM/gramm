/**
 * Deterministic mock brushing data. Feed the same (year, month, day) and you
 * get the same result every render — no flicker, no surprises. Replace the
 * `brushingForMonth` export with a real data source in task 9.
 */

export type BrushingDay = {
  /** ISO day-of-month (1-based). */
  day: number;
  /** Seconds brushed in the morning, or undefined if not recorded. */
  morningSeconds?: number;
  /** Seconds brushed in the evening, or undefined if not recorded. */
  eveningSeconds?: number;
};

/**
 * Cheap pseudo-random in [0, 1) seeded by four small ints. Good enough to
 * look varied in the UI; not cryptographically anything.
 */
const hash = (a: number, b: number, c: number, d: number): number => {
  let h = (a * 374761393 + b * 668265263 + c * 2147483647 + d * 1013904223) >>> 0;
  h = Math.imul(h ^ (h >>> 15), 2246822507);
  h = Math.imul(h ^ (h >>> 13), 3266489909);
  h ^= h >>> 16;
  return (h >>> 0) / 0xffffffff;
};

/**
 * Roll a seconds value for one brushing slot. ~15% of slots return undefined
 * (missed); otherwise a value in 0-150s with a slight bias toward the "good"
 * range so the calendar doesn't look uniformly bad.
 */
const slotSeconds = (year: number, month: number, day: number, slot: 0 | 1): number | undefined => {
  const r = hash(year, month, day, slot);
  if (r < 0.12) return undefined;
  if (r < 0.22) return Math.floor(hash(year, month, day, slot + 10) * 30);
  if (r < 0.45) return 30 + Math.floor(hash(year, month, day, slot + 20) * 30);
  if (r < 0.75) return 60 + Math.floor(hash(year, month, day, slot + 30) * 30);
  return 90 + Math.floor(hash(year, month, day, slot + 40) * 60);
};

/**
 * Generate one month of brushing data. `month` is 0-indexed like Date.
 * Future days (relative to `today`) return undefined for both slots.
 */
export const brushingForMonth = (
  year: number,
  month: number,
  today: Date = new Date(),
): BrushingDay[] => {
  const daysInMonth = new Date(year, month + 1, 0).getDate();
  const todayY = today.getFullYear();
  const todayM = today.getMonth();
  const todayD = today.getDate();

  const out: BrushingDay[] = [];
  for (let day = 1; day <= daysInMonth; day++) {
    const isFuture =
      year > todayY ||
      (year === todayY && month > todayM) ||
      (year === todayY && month === todayM && day > todayD);

    if (isFuture) {
      out.push({ day });
      continue;
    }

    out.push({
      day,
      morningSeconds: slotSeconds(year, month, day, 0),
      eveningSeconds: slotSeconds(year, month, day, 1),
    });
  }
  return out;
};
