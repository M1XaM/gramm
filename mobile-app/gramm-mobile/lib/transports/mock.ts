/**
 * In-process device simulator. Matches the cadence/distribution of the old
 * server-side simulator (server/app/routes/device_stream.py) so the UI looks
 * identical without any network. Replace with the BLE transport once the
 * firmware is ready.
 */

import type {
  DeviceInfo,
  DeviceMessage,
  DeviceTransport,
  TransportHandlers,
  WeightSlot,
} from './types';

const STREAM_INTERVAL_MS = 200;
const HANDSHAKE_MS = 400;

const MOCK_DEVICE: DeviceInfo = { id: 'mock-gramm-001', name: 'Mock Gramm' };

const simulateMessage = (): DeviceMessage => {
  const ts = Date.now();
  const r = Math.random();
  if (r < 0.1) {
    return { ts, type: 'button', value: Math.random() < 0.5 };
  }
  if (r < 0.25) {
    return { ts, type: 'battery', value: 60 + Math.floor(Math.random() * 40) };
  }
  if (r < 0.55) {
    return { ts, type: 'mic', value: Math.floor(Math.random() * 91) };
  }
  const grams = Math.round((Math.random() * 30 + Math.random() * 200) * 10) / 10;
  return { ts, type: 'loadcell', value: grams };
};

export const createMockTransport = (): DeviceTransport => {
  const subs = new Set<TransportHandlers>();
  let interval: ReturnType<typeof setInterval> | null = null;
  let handshakeTimer: ReturnType<typeof setTimeout> | null = null;
  let status: 'disconnected' | 'connecting' | 'connected' = 'disconnected';

  let device: DeviceInfo | null = null;

  const setStatus = (next: typeof status) => {
    status = next;
    subs.forEach((s) => s.onStatus(next));
  };

  const emit = (msg: DeviceMessage) => {
    subs.forEach((s) => s.onMessage(msg));
  };

  const emitDevice = (d: DeviceInfo | null) => {
    device = d;
    subs.forEach((s) => s.onDevice(d));
  };

  const stopStream = () => {
    if (interval) {
      clearInterval(interval);
      interval = null;
    }
    if (handshakeTimer) {
      clearTimeout(handshakeTimer);
      handshakeTimer = null;
    }
  };

  return {
    connect() {
      if (status !== 'disconnected') return;
      setStatus('connecting');
      handshakeTimer = setTimeout(() => {
        handshakeTimer = null;
        emitDevice(MOCK_DEVICE);
        setStatus('connected');
        interval = setInterval(() => emit(simulateMessage()), STREAM_INTERVAL_MS);
      }, HANDSHAKE_MS);
    },
    disconnect() {
      stopStream();
      if (device !== null) emitDevice(null);
      if (status !== 'disconnected') setStatus('disconnected');
    },
    subscribe(handlers) {
      subs.add(handlers);
      // Replay current status + device so a fresh subscriber gets in sync.
      handlers.onStatus(status);
      handlers.onDevice(device);
      return () => {
        subs.delete(handlers);
      };
    },
    resetAllWeights() {
      console.log('[mock] resetAllWeights');
    },
    saveWeightSlot(slot: WeightSlot) {
      console.log('[mock] saveWeightSlot:', slot);
    },
  };
};
