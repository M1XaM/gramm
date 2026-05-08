import type { BrushingDay } from '@/lib/mock-brushing';

export type Stats = {
  /** Mean brushing duration in seconds across all recorded sessions (both slots, whichever are present). Null if no sessions. */
  avgSeconds: number | null;
  /** Longest run of days with at least one recorded session (morning OR evening). */
  maxBrushStreak: number;
  /** Longest run of days with no recorded session (excluding future days). */
  maxMissStreak: number;
  /** Total number of recorded sessions (for context on recommendations). */
  totalSessions: number;
  /** Plain-text recommendations derived from the numbers. */
  recommendations: string[];
};

/**
 * Collapses a list of `BrushingDay` rows into display stats. Treats "day with
 * data" as any day where at least one slot is present (including 0s to
 * represent an acknowledged miss). A day with no slot data at all counts as
 * missed.
 */
export const computeStats = (days: BrushingDay[]): Stats => {
  const sessions: number[] = [];
  let hadAny = false;

  const dayHasSession = days.map((d) => {
    const m = typeof d.morningSeconds === 'number' ? d.morningSeconds : null;
    const e = typeof d.eveningSeconds === 'number' ? d.eveningSeconds : null;
    if (m === null && e === null) return null;
    hadAny = true;
    if (m !== null) sessions.push(m);
    if (e !== null) sessions.push(e);
    return (m ?? 0) > 0 || (e ?? 0) > 0;
  });

  // Streaks: walk over days we have data for (nulls = future / unknown, skip).
  let maxBrush = 0;
  let maxMiss = 0;
  let curBrush = 0;
  let curMiss = 0;
  for (const hit of dayHasSession) {
    if (hit === null) {
      curBrush = 0;
      curMiss = 0;
      continue;
    }
    if (hit) {
      curBrush += 1;
      curMiss = 0;
      if (curBrush > maxBrush) maxBrush = curBrush;
    } else {
      curMiss += 1;
      curBrush = 0;
      if (curMiss > maxMiss) maxMiss = curMiss;
    }
  }

  const totalSeconds = sessions.reduce((a, b) => a + b, 0);
  const avgSeconds = sessions.length === 0 ? null : totalSeconds / sessions.length;

  const recommendations: string[] = [];
  if (!hadAny) {
    recommendations.push('Connect your device to start tracking.');
  } else {
    if (avgSeconds !== null && avgSeconds < 90) {
      recommendations.push('Aim for 2 minutes per session — try brushing a bit longer.');
    }
    if (avgSeconds !== null && avgSeconds >= 120) {
      recommendations.push('You are hitting the 2-minute target. Keep it up.');
    }
    if (maxMiss >= 3) {
      recommendations.push(`You missed ${maxMiss} days in a row — set a reminder.`);
    }
    if (maxBrush >= 7) {
      recommendations.push(`Nice — a ${maxBrush}-day streak. Consistency matters.`);
    }
    if (recommendations.length === 0) {
      recommendations.push('Keep going. Small consistent sessions beat the occasional long one.');
    }
  }

  return {
    avgSeconds,
    maxBrushStreak: maxBrush,
    maxMissStreak: maxMiss,
    totalSessions: sessions.length,
    recommendations,
  };
};

/** Formats a seconds value as "m:ss", or "—" for null. */
export const formatDuration = (seconds: number | null): string => {
  if (seconds === null) return '—';
  const s = Math.round(seconds);
  const m = Math.floor(s / 60);
  const rem = s % 60;
  return `${m}:${rem.toString().padStart(2, '0')}`;
};
