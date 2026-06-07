import { useCallback, useEffect, useRef, useState } from 'react';

import { createDeviceTransport } from '@/lib/transports';
import type {
  DeviceInfo,
  DeviceMessage,
  DeviceTransport,
  Status,
  WeightSlot,
} from '@/lib/transports';
import { addDeviceSessions } from '@/lib/session-store';

/**
 * Live device connection. Holds a `DeviceTransport` (Web Bluetooth on web,
 * mock on native today, react-native-ble-plx later) and exposes a stable
 * React-friendly API to the Connection screen and Dev Console. Swap
 * implementations in `lib/transports/index.ts`.
 */

export type { DeviceInfo, DeviceMessage, Status, WeightSlot } from '@/lib/transports';

export type Connection = {
  status: Status;
  device: DeviceInfo | null;
  lastConnectedAt: Date | null;
  batteryPercent: number | null;
  messages: DeviceMessage[];
};

export type ConnectionApi = Connection & {
  connect: () => void;
  disconnect: () => void;
  clearMessages: () => void;
  resetAllWeights: () => void;
  saveWeightSlot: (slot: WeightSlot) => void;
};

const MAX_MESSAGES = 100;

export const useConnection = (): ConnectionApi => {
  const [conn, setConn] = useState<Connection>({
    status: 'disconnected',
    device: null,
    lastConnectedAt: null,
    batteryPercent: null,
    messages: [],
  });

  const transportRef = useRef<DeviceTransport | null>(null);
  if (transportRef.current === null) {
    transportRef.current = createDeviceTransport();
  }

  useEffect(() => {
    const transport = transportRef.current;
    if (!transport) return;

    const unsubscribe = transport.subscribe({
      onStatus: (status) => {
        console.log('[useConnection] status:', status);
        setConn((c) => ({
          ...c,
          status,
          lastConnectedAt: status === 'connected' ? new Date() : c.lastConnectedAt,
        }));
      },
      onDevice: (device) => {
        console.log('[useConnection] device:', device);
        setConn((c) => ({ ...c, device }));
      },
      onMessage: (msg) => {
        console.log('[useConnection] message:', msg);
        setConn((c) => {
          const next = [msg, ...c.messages].slice(0, MAX_MESSAGES);
          const nextBattery =
            msg.type === 'battery' && typeof msg.value === 'number'
              ? msg.value
              : c.batteryPercent;
          return { ...c, messages: next, batteryPercent: nextBattery };
        });
      },
      onSessions: (sessions) => {
        console.log('[useConnection] sessions:', sessions);
        // Fold completed sessions into the shared store so the calendar/stats
        // pick them up (independent of the backend server).
        addDeviceSessions(sessions);
      },
    });

    return () => {
      unsubscribe();
      transport.disconnect();
    };
  }, []);

  const connect = useCallback(() => {
    transportRef.current?.connect();
  }, []);

  const disconnect = useCallback(() => {
    transportRef.current?.disconnect();
  }, []);

  const clearMessages = useCallback(() => {
    setConn((c) => ({ ...c, messages: [] }));
  }, []);

  const resetAllWeights = useCallback(() => {
    console.log('[useConnection] resetAllWeights');
    transportRef.current?.resetAllWeights();
  }, []);

  const saveWeightSlot = useCallback((slot: WeightSlot) => {
    console.log('[useConnection] saveWeightSlot:', slot);
    transportRef.current?.saveWeightSlot(slot);
  }, []);

  return {
    ...conn,
    connect,
    disconnect,
    clearMessages,
    resetAllWeights,
    saveWeightSlot,
  };
};
