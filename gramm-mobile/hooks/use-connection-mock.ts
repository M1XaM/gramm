import { useCallback, useEffect, useRef, useState } from 'react';

/**
 * Mock device connection + message stream. Replace the internals with a real
 * BLE or WebSocket transport in task 9 — the public shape of this hook is the
 * contract the UI depends on.
 */

export type Status = 'disconnected' | 'connecting' | 'connected';

export type DeviceMessage = {
  /** Local receipt time in ms since epoch. */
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

function randomLoadCell(): number {
  // Rough grams reading; idle ~5g, peaks during brushing.
  return Math.round((Math.random() * 30 + Math.random() * 200) * 10) / 10;
}

function rollMessage(): DeviceMessage {
  const ts = Date.now();
  const r = Math.random();
  if (r < 0.1) return { ts, type: 'button', value: Math.random() < 0.5 };
  if (r < 0.25) return { ts, type: 'battery', value: Math.floor(60 + Math.random() * 40) };
  if (r < 0.55) return { ts, type: 'mic', value: Math.round(Math.random() * 90) };
  return { ts, type: 'loadcell', value: randomLoadCell() };
}

export function useConnectionMock(): ConnectionApi {
  const [conn, setConn] = useState<Connection>({
    status: 'disconnected',
    lastConnectedAt: null,
    batteryPercent: null,
    messages: [],
  });

  const intervalRef = useRef<ReturnType<typeof setInterval> | null>(null);
  const connectTimerRef = useRef<ReturnType<typeof setTimeout> | null>(null);

  const startStream = useCallback(() => {
    if (intervalRef.current) return;
    intervalRef.current = setInterval(() => {
      setConn((c) => {
        if (c.status !== 'connected') return c;
        const msg = rollMessage();
        const next = [msg, ...c.messages].slice(0, MAX_MESSAGES);
        const nextBattery =
          msg.type === 'battery' && typeof msg.value === 'number'
            ? msg.value
            : c.batteryPercent;
        return { ...c, messages: next, batteryPercent: nextBattery };
      });
    }, 800);
  }, []);

  const stopStream = useCallback(() => {
    if (intervalRef.current) {
      clearInterval(intervalRef.current);
      intervalRef.current = null;
    }
  }, []);

  const connect = useCallback(() => {
    setConn((c) => ({ ...c, status: 'connecting' }));
    connectTimerRef.current = setTimeout(() => {
      setConn((c) => ({
        ...c,
        status: 'connected',
        lastConnectedAt: new Date(),
        batteryPercent: c.batteryPercent ?? 74,
      }));
      startStream();
    }, 1200);
  }, [startStream]);

  const disconnect = useCallback(() => {
    if (connectTimerRef.current) {
      clearTimeout(connectTimerRef.current);
      connectTimerRef.current = null;
    }
    stopStream();
    setConn((c) => ({ ...c, status: 'disconnected' }));
  }, [stopStream]);

  const clearMessages = useCallback(() => {
    setConn((c) => ({ ...c, messages: [] }));
  }, []);

  useEffect(() => {
    return () => {
      stopStream();
      if (connectTimerRef.current) clearTimeout(connectTimerRef.current);
    };
  }, [stopStream]);

  return { ...conn, connect, disconnect, clearMessages };
}
