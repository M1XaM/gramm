import { useEffect, useMemo, useState, useSyncExternalStore } from 'react';

import { ApiError, getDaily, toIsoDate, type DailyDto } from '@/lib/api';
import { emptyMonth, type BrushingDay } from '@/lib/brushing';
import {
  getDeviceSessionsServerSnapshot,
  getDeviceSessionsSnapshot,
  subscribeDeviceSessions,
  type DeviceDayMap,
} from '@/lib/session-store';

/**
 * Brushing history for the calendar + stats screens. Two real sources, no
 * simulation: the backend server's `/brushing/daily` endpoint AND the device's
 * own sessions received over BLE (lib/session-store). Device sessions take
 * precedence for the slots they fill, so a session that just finished shows up
 * immediately — even with the server offline.
 */

export type HistoryState = {
  days: BrushingDay[];
  loading: boolean;
  error: Error | null;
  /** True when at least one day came from the server. */
  fromServer: boolean;
};

const pad2 = (n: number) => String(n).padStart(2, '0');
const dayKey = (year: number, month: number, day: number) =>
  `${year}-${pad2(month + 1)}-${pad2(day)}`;

const dailyByDay = (dto: DailyDto[]): Map<number, DailyDto> => {
  const map = new Map<number, DailyDto>();
  for (const row of dto) {
    const day = Number(row.date.slice(8, 10)); // row.date is YYYY-MM-DD
    if (!Number.isNaN(day)) map.set(day, row);
  }
  return map;
};

// Build one month: empty scaffold ← server rows ← device sessions (device wins
// per slot it fills). `month` is 0-indexed like Date.
const overlayMonth = (
  year: number,
  month: number,
  serverRows: DailyDto[],
  deviceMap: DeviceDayMap,
): { days: BrushingDay[]; fromServer: boolean } => {
  const byDay = dailyByDay(serverRows);
  let fromServer = false;

  const days = emptyMonth(year, month).map((d) => {
    let morning: number | undefined;
    let evening: number | undefined;

    const row = byDay.get(d.day);
    if (row) {
      fromServer = true;
      morning = row.morning_seconds ?? undefined;
      evening = row.evening_seconds ?? undefined;
    }

    const dev = deviceMap[dayKey(year, month, d.day)];
    if (dev) {
      if (dev.morningSeconds !== undefined) morning = dev.morningSeconds;
      if (dev.eveningSeconds !== undefined) evening = dev.eveningSeconds;
    }

    if (morning === undefined && evening === undefined) return d;
    return { day: d.day, morningSeconds: morning, eveningSeconds: evening };
  });

  return { days, fromServer };
};

const overlayMonths = (
  start: Date,
  end: Date,
  serverRows: DailyDto[],
  deviceMap: DeviceDayMap,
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
    const merged = overlayMonth(y, m, monthRows, deviceMap);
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

type ServerState = { rows: DailyDto[]; loading: boolean; error: Error | null };

const useDeviceMap = (): DeviceDayMap =>
  useSyncExternalStore(
    subscribeDeviceSessions,
    getDeviceSessionsSnapshot,
    getDeviceSessionsServerSnapshot,
  );

export const useBrushingMonth = (year: number, month: number, today: Date): HistoryState => {
  const deviceMap = useDeviceMap();
  const [server, setServer] = useState<ServerState>({ rows: [], loading: true, error: null });

  useEffect(() => {
    let cancelled = false;
    setServer((s) => ({ ...s, loading: true, error: null }));

    const from = toIsoDate(new Date(year, month, 1));
    const to = toIsoDate(new Date(year, month + 1, 0));

    getDaily(from, to)
      .then((rows) => {
        if (!cancelled) setServer({ rows, loading: false, error: null });
      })
      .catch((err: unknown) => {
        if (cancelled) return;
        // Server unreachable — device sessions still render (no simulation).
        const error = err instanceof Error ? err : new ApiError(0, 'Unknown error');
        setServer({ rows: [], loading: false, error });
      });

    return () => {
      cancelled = true;
    };
  }, [year, month, today]);

  const { days, fromServer } = useMemo(
    () => overlayMonth(year, month, server.rows, deviceMap),
    [year, month, server.rows, deviceMap],
  );

  return { days, loading: server.loading, error: server.error, fromServer };
};

export const useBrushingRange = (start: Date, end: Date): HistoryState => {
  const deviceMap = useDeviceMap();
  const [server, setServer] = useState<ServerState>({ rows: [], loading: true, error: null });

  // Stable keys for the effect — Date references would re-fire every render.
  const startKey = toIsoDate(start);
  const endKey = toIsoDate(end);

  useEffect(() => {
    let cancelled = false;
    setServer((s) => ({ ...s, loading: true, error: null }));

    getDaily(startKey, endKey)
      .then((rows) => {
        if (!cancelled) setServer({ rows, loading: false, error: null });
      })
      .catch((err: unknown) => {
        if (cancelled) return;
        const error = err instanceof Error ? err : new ApiError(0, 'Unknown error');
        setServer({ rows: [], loading: false, error });
      });

    return () => {
      cancelled = true;
    };
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [startKey, endKey]);

  const { days, fromServer } = useMemo(
    () => overlayMonths(start, end, server.rows, deviceMap),
    // start/end captured via stable keys; deviceMap/rows drive recompute.
    // eslint-disable-next-line react-hooks/exhaustive-deps
    [startKey, endKey, server.rows, deviceMap],
  );

  return { days, loading: server.loading, error: server.error, fromServer };
};
