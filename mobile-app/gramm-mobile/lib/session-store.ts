/**
 * Client-side store of brushing sessions received from the device over BLE.
 *
 * The device pushes its stored sessions when the app (re)connects and subscribes
 * to the Sessions characteristic. We fold each session into a per-day map keyed
 * by local date (YYYY-MM-DD), split into morning/evening slots, and expose it to
 * the calendar/stats via `useSyncExternalStore`. This is what makes a finished
 * session actually show up on the calendar — it does not depend on the backend
 * server being reachable. Persisted to localStorage on web so it survives reload.
 */

import { toIsoDate } from '@/lib/api';
import type { DeviceSession } from '@/lib/transports/types';

export type DayBrush = { morningSeconds?: number; eveningSeconds?: number };
export type DeviceDayMap = Record<string, DayBrush>;

const STORAGE_KEY = 'gramm.deviceSessions.v1';
// Below this the device clock was clearly never synced (0 / boot-relative); fall
// back to the app's receive time so the session lands on today, not 1970.
const VALID_EPOCH_MIN = 1577836800; // 2020-01-01 UTC

const EMPTY: DeviceDayMap = {};

const loadInitial = (): DeviceDayMap => {
  try {
    if (typeof localStorage !== 'undefined') {
      const raw = localStorage.getItem(STORAGE_KEY);
      if (raw) return JSON.parse(raw) as DeviceDayMap;
    }
  } catch {
    // Corrupt/unavailable storage — start empty.
  }
  return {};
};

let dayMap: DeviceDayMap = loadInitial();
const listeners = new Set<() => void>();

const persist = () => {
  try {
    if (typeof localStorage !== 'undefined') {
      localStorage.setItem(STORAGE_KEY, JSON.stringify(dayMap));
    }
  } catch {
    // Best-effort; persistence is optional.
  }
};

const emit = () => listeners.forEach((l) => l());

/** Fold a batch of device sessions into the per-day map. */
export const addDeviceSessions = (
  sessions: DeviceSession[],
  receivedAtMs: number = Date.now(),
): void => {
  if (!sessions.length) return;
  const next: DeviceDayMap = { ...dayMap };
  for (const s of sessions) {
    const ms = s.unixTime > VALID_EPOCH_MIN ? s.unixTime * 1000 : receivedAtMs;
    const d = new Date(ms);
    const key = toIsoDate(d);
    const slot: keyof DayBrush = d.getHours() < 12 ? 'morningSeconds' : 'eveningSeconds';
    const prev = next[key] ?? {};
    // Keep the longest brushing time if several sessions land in the same slot.
    const seconds = Math.max(prev[slot] ?? 0, s.brushingSec);
    next[key] = { ...prev, [slot]: seconds };
  }
  dayMap = next;
  persist();
  emit();
};

/** For tests / a manual "clear history" action. */
export const clearDeviceSessions = (): void => {
  dayMap = {};
  persist();
  emit();
};

export const subscribeDeviceSessions = (cb: () => void): (() => void) => {
  listeners.add(cb);
  return () => {
    listeners.delete(cb);
  };
};

export const getDeviceSessionsSnapshot = (): DeviceDayMap => dayMap;
// Stable empty snapshot for server-side rendering (no localStorage there).
export const getDeviceSessionsServerSnapshot = (): DeviceDayMap => EMPTY;
