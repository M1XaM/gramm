/**
 * HTTP client for the Gramm server (`/server` directory). Set
 * `EXPO_PUBLIC_API_URL` in `.env` (or your shell) to point at a non-default
 * host — typically the dev machine's LAN IP for physical devices, or
 * `http://10.0.2.2:8000` for the Android emulator.
 *
 * Web/iOS simulator can use the default. Schemas mirror server/app/schemas.py.
 */

const DEFAULT_BASE_URL = 'http://localhost:8000';

export const API_BASE_URL: string =
  (typeof process !== 'undefined' && process.env?.EXPO_PUBLIC_API_URL) || DEFAULT_BASE_URL;

export const WS_BASE_URL: string = API_BASE_URL.replace(/^http/, 'ws');

export type Slot = 'morning' | 'evening';

export type SessionDto = {
  date: string;
  slot: Slot;
  seconds: number;
};

export type DailyDto = {
  date: string;
  morning_seconds: number | null;
  evening_seconds: number | null;
};

class ApiError extends Error {
  status: number;
  constructor(status: number, message: string) {
    super(message);
    this.status = status;
    this.name = 'ApiError';
  }
}

const request = async <T>(path: string, init?: RequestInit): Promise<T> => {
  const res = await fetch(`${API_BASE_URL}${path}`, {
    ...init,
    headers: {
      'Content-Type': 'application/json',
      ...(init?.headers ?? {}),
    },
  });
  if (!res.ok) {
    const text = await res.text().catch(() => '');
    throw new ApiError(res.status, `${res.status} ${res.statusText}${text ? `: ${text}` : ''}`);
  }
  return (await res.json()) as T;
};

const toIsoDate = (d: Date): string => {
  // Server expects YYYY-MM-DD; .toISOString() includes time + Z. Use local
  // components so "today" matches the user's wall clock.
  const y = d.getFullYear();
  const m = String(d.getMonth() + 1).padStart(2, '0');
  const day = String(d.getDate()).padStart(2, '0');
  return `${y}-${m}-${day}`;
};

export const getHealth = async (): Promise<{ status: 'ok' }> => request('/health');

export const getDaily = async (from: Date | string, to: Date | string): Promise<DailyDto[]> => {
  const f = typeof from === 'string' ? from : toIsoDate(from);
  const t = typeof to === 'string' ? to : toIsoDate(to);
  return request(`/brushing/daily?from=${encodeURIComponent(f)}&to=${encodeURIComponent(t)}`);
};

export const getSessions = async (from: Date | string, to: Date | string): Promise<SessionDto[]> => {
  const f = typeof from === 'string' ? from : toIsoDate(from);
  const t = typeof to === 'string' ? to : toIsoDate(to);
  return request(`/brushing/sessions?from=${encodeURIComponent(f)}&to=${encodeURIComponent(t)}`);
};

export const postSession = async (
  date: Date | string,
  slot: Slot,
  seconds: number,
): Promise<SessionDto> => {
  const d = typeof date === 'string' ? date : toIsoDate(date);
  return request('/brushing/sessions', {
    method: 'POST',
    body: JSON.stringify({ date: d, slot, seconds }),
  });
};

export { ApiError, toIsoDate };
