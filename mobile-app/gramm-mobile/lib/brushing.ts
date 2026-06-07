/**
 * Brushing-history types + the empty month scaffold the calendar/stats render
 * before real data is overlaid. There is intentionally NO simulated/random data
 * here: the calendar shows only what the device has actually recorded. Days with
 * no recorded session render as empty circles.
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
 * One month of day slots (1..daysInMonth) with no recorded brushing. This is
 * just the calendar grid scaffold — real values are overlaid from device data.
 * `month` is 0-indexed like `Date`.
 */
export const emptyMonth = (year: number, month: number): BrushingDay[] => {
  const daysInMonth = new Date(year, month + 1, 0).getDate();
  const out: BrushingDay[] = [];
  for (let day = 1; day <= daysInMonth; day++) {
    out.push({ day });
  }
  return out;
};
