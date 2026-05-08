import { useEffect, useState } from 'react';

import { ApiError, getDaily, toIsoDate, type DailyDto } from '@/lib/api';
import { brushingForMonth, type BrushingDay } from '@/lib/mock-brushing';

/**
 * Brushing history fetched from the server's `/brushing/daily` endpoint and
 * shaped into the existing `BrushingDay[]` contract used by the calendar +
 * stats screens. While a real device is not yet pushing data, the server's
 * table is empty for most days — fall back to deterministic mock entries so
 * the UI looks alive. Days the server *does* return override the mock.
 */

export type HistoryState = {
  days: BrushingDay[];
  loading: boolean;
  error: Error | null;
  /** True when at least one day came from the server (vs. all mock). */
  fromServer: boolean;
};

const dailyByDay = (dto: DailyDto[]): Map<number, DailyDto> => {
  const map = new Map<number, DailyDto>();
  for (const row of dto) {
    // row.date is YYYY-MM-DD
    const day = Number(row.date.slice(8, 10));
    if (!Number.isNaN(day)) map.set(day, row);
  }
  return map;
};

const mergeWithMock = (
  year: number,
  month: number,
  today: Date,
  serverRows: DailyDto[],
): { days: BrushingDay[]; fromServer: boolean } => {
  const mock = brushingForMonth(year, month, today);
  if (serverRows.length === 0) return { days: mock, fromServer: false };

  const byDay = dailyByDay(serverRows);
  const merged = mock.map((d) => {
    const row = byDay.get(d.day);
    if (!row) return d;
    return {
      day: d.day,
      morningSeconds: row.morning_seconds ?? undefined,
      eveningSeconds: row.evening_seconds ?? undefined,
    };
  });
  return { days: merged, fromServer: true };
};

const stitchMonths = (start: Date, end: Date, today: Date): BrushingDay[] => {
  const out: BrushingDay[] = [];
  let y = start.getFullYear();
  let m = start.getMonth();
  const endY = end.getFullYear();
  const endM = end.getMonth();
  while (y < endY || (y === endY && m <= endM)) {
    out.push(...brushingForMonth(y, m, today));
    if (m === 11) {
      y += 1;
      m = 0;
    } else {
      m += 1;
    }
  }
  return out;
};

const stitchMonthsWithServer = (
  start: Date,
  end: Date,
  today: Date,
  serverRows: DailyDto[],
): { days: BrushingDay[]; fromServer: boolean } => {
  const out: BrushingDay[] = [];
  let y = start.getFullYear();
  let m = start.getMonth();
  const endY = end.getFullYear();
  const endM = end.getMonth();
  let any = false;
  while (y < endY || (y === endY && m <= endM)) {
    const monthRows = serverRows.filter((r) => {
      const ry = Number(r.date.slice(0, 4));
      const rm = Number(r.date.slice(5, 7)) - 1;
      return ry === y && rm === m;
    });
    const merged = mergeWithMock(y, m, today, monthRows);
    if (merged.fromServer) any = true;
    out.push(...merged.days);
    if (m === 11) {
      y += 1;
      m = 0;
    } else {
      m += 1;
    }
  }
  return { days: out, fromServer: any };
};

export const useBrushingMonth = (year: number, month: number, today: Date): HistoryState => {
  const [state, setState] = useState<HistoryState>(() => ({
    days: brushingForMonth(year, month, today),
    loading: true,
    error: null,
    fromServer: false,
  }));

  useEffect(() => {
    let cancelled = false;
    setState((s) => ({ ...s, loading: true, error: null }));

    const from = toIsoDate(new Date(year, month, 1));
    const to = toIsoDate(new Date(year, month + 1, 0));

    getDaily(from, to)
      .then((rows) => {
        if (cancelled) return;
        const { days, fromServer } = mergeWithMock(year, month, today, rows);
        setState({ days, loading: false, error: null, fromServer });
      })
      .catch((err: unknown) => {
        if (cancelled) return;
        // Server unreachable / not running — keep the mock so the UI works
        // offline. Surface the error so the caller can show a banner if it
        // wants to.
        const error = err instanceof Error ? err : new ApiError(0, 'Unknown error');
        setState({
          days: brushingForMonth(year, month, today),
          loading: false,
          error,
          fromServer: false,
        });
      });

    return () => {
      cancelled = true;
    };
  }, [year, month, today]);

  return state;
};

export const useBrushingRange = (start: Date, end: Date): HistoryState => {
  // start/end are full Dates; we re-derive month windows because the existing
  // BrushingDay[] is implicitly per-month. For "last 60 days" we just stitch
  // two months together — same shape as `last60DaysOfBrushing` did.
  const [state, setState] = useState<HistoryState>(() => ({
    days: stitchMonths(start, end, end),
    loading: true,
    error: null,
    fromServer: false,
  }));

  // Stable keys for the effect — Date references would re-fire every render.
  const startKey = toIsoDate(start);
  const endKey = toIsoDate(end);

  useEffect(() => {
    let cancelled = false;
    setState((s) => ({ ...s, loading: true, error: null }));

    getDaily(startKey, endKey)
      .then((rows) => {
        if (cancelled) return;
        const today = new Date(endKey + 'T00:00:00');
        const merged = stitchMonthsWithServer(start, end, today, rows);
        setState({
          days: merged.days,
          loading: false,
          error: null,
          fromServer: merged.fromServer,
        });
      })
      .catch((err: unknown) => {
        if (cancelled) return;
        const error = err instanceof Error ? err : new ApiError(0, 'Unknown error');
        setState({
          days: stitchMonths(start, end, end),
          loading: false,
          error,
          fromServer: false,
        });
      });

    return () => {
      cancelled = true;
    };
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [startKey, endKey]);

  return state;
};
