import { useCallback, useEffect, useRef, useState } from 'react';

import { WS_BASE_URL } from '@/lib/api';

/**
 * Live device connection. Wraps a WebSocket to `/device/stream` on the Gramm
 * server. Public shape matches the previous `useConnectionMock` so the UI
 * (Connection screen + Dev Console) is unchanged.
 *
 * Replaces the mock from task 7. Replace the server-side simulator with real
 * device fan-out once the ESP32 firmware can push readings up.
 */

export type Status = 'disconnected' | 'connecting' | 'connected';

export type DeviceMessage = {
  /** Local receipt time in ms since epoch. Falls back to wall clock if the
   *  server didn't include `ts`. */
  ts: number;
  type: 'battery' | 'loadcell' | 'button' | 'mic';
  value: number | boolean;
};

export type Connection = {
  status: Status;
  lastConnectedAt: Date | null;
  batteryPercent: number | null;
  messages: DeviceMessage[];
};

export type ConnectionApi = Connection & {
  connect: () => void;
  disconnect: () => void;
  clearMessages: () => void;
};

const MAX_MESSAGES = 100;
const VALID_TYPES = new Set(['battery', 'loadcell', 'button', 'mic']);

const parseDeviceMessage = (raw: unknown): DeviceMessage | null => {
  if (!raw || typeof raw !== 'object') return null;
  const obj = raw as Record<string, unknown>;
  const type = obj.type;
  if (typeof type !== 'string' || !VALID_TYPES.has(type)) return null;
  const value = obj.value;
  if (typeof value !== 'number' && typeof value !== 'boolean') return null;
  const ts = typeof obj.ts === 'number' ? obj.ts : Date.now();
  return { ts, type: type as DeviceMessage['type'], value };
};

export const useConnection = (): ConnectionApi => {
  const [conn, setConn] = useState<Connection>({
    status: 'disconnected',
    lastConnectedAt: null,
    batteryPercent: null,
    messages: [],
  });

  const wsRef = useRef<WebSocket | null>(null);
  // Track whether the user explicitly asked to disconnect, so onclose doesn't
  // race against a manual disconnect and resurrect 'connecting' state.
  const intentRef = useRef<'open' | 'closed'>('closed');

  const cleanup = useCallback(() => {
    const ws = wsRef.current;
    wsRef.current = null;
    if (ws) {
      ws.onopen = null;
      ws.onmessage = null;
      ws.onerror = null;
      ws.onclose = null;
      if (ws.readyState === WebSocket.OPEN || ws.readyState === WebSocket.CONNECTING) {
        try {
          ws.close();
        } catch {
          // ignore — we're tearing down
        }
      }
    }
  }, []);

  const connect = useCallback(() => {
    if (wsRef.current) return; // already connecting/connected
    intentRef.current = 'open';
    setConn((c) => ({ ...c, status: 'connecting' }));

    let ws: WebSocket;
    try {
      ws = new WebSocket(`${WS_BASE_URL}/device/stream`);
    } catch {
      setConn((c) => ({ ...c, status: 'disconnected' }));
      return;
    }
    wsRef.current = ws;

    ws.onopen = () => {
      setConn((c) => ({
        ...c,
        status: 'connected',
        lastConnectedAt: new Date(),
      }));
    };

    ws.onmessage = (ev) => {
      let data: unknown;
      try {
        data = JSON.parse(typeof ev.data === 'string' ? ev.data : String(ev.data));
      } catch {
        return;
      }

      // Server sends a hello frame on connect — ignore for the message buffer
      // but it's a useful signal that the socket is live.
      if (data && typeof data === 'object' && (data as { type?: string }).type === 'hello') {
        return;
      }

      const msg = parseDeviceMessage(data);
      if (!msg) return;

      setConn((c) => {
        const next = [msg, ...c.messages].slice(0, MAX_MESSAGES);
        const nextBattery =
          msg.type === 'battery' && typeof msg.value === 'number'
            ? msg.value
            : c.batteryPercent;
        return { ...c, messages: next, batteryPercent: nextBattery };
      });
    };

    ws.onerror = () => {
      // The browser/RN WebSocket spec fires onerror without a useful payload;
      // onclose follows shortly. Surface the failure as a disconnect so the
      // UI can offer a Retry.
      setConn((c) => ({ ...c, status: 'disconnected' }));
    };

    ws.onclose = () => {
      cleanup();
      setConn((c) => ({ ...c, status: 'disconnected' }));
      intentRef.current = 'closed';
    };
  }, [cleanup]);

  const disconnect = useCallback(() => {
    intentRef.current = 'closed';
    cleanup();
    setConn((c) => ({ ...c, status: 'disconnected' }));
  }, [cleanup]);

  const clearMessages = useCallback(() => {
    setConn((c) => ({ ...c, messages: [] }));
  }, []);

  useEffect(() => {
    return () => cleanup();
  }, [cleanup]);

  return { ...conn, connect, disconnect, clearMessages };
};
