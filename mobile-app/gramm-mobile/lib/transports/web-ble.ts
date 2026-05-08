/**
 * Web Bluetooth transport. Pops the browser's device picker on `connect()`
 * and reports the chosen device back to the UI.
 *
 * Constraints baked into the Web Bluetooth API:
 *   - Chromium-only (Chrome/Edge/Opera). Firefox + Safari have no API; we
 *     log a warning and stay disconnected.
 *   - Secure context required (HTTPS or http://localhost). Expo's `web` dev
 *     server on localhost satisfies this.
 *   - `requestDevice` MUST be called from a user gesture (button press).
 *     The Connection screen's "Connect" button satisfies this.
 *   - The browser can NOT enumerate OS-paired devices. The picker is the
 *     only way a page learns of a device.
 *
 * `acceptAllDevices: true` is intentional: the Gramm firmware doesn't
 * advertise a custom service yet. Once it does, swap to a `filters: [...]`
 * with the service UUID so the picker only lists Gramm devices.
 */

import type { DeviceInfo, DeviceTransport, Status, TransportHandlers } from './types';

// Minimal local Web Bluetooth typings — enough for what we touch here. The
// full surface lives in `@types/web-bluetooth`; we keep these inline so the
// file is self-contained and we don't add a dep just for one transport.
type GattServer = { connected: boolean; disconnect: () => void };
type BtDevice = {
  id: string;
  name?: string;
  gatt?: { connect: () => Promise<GattServer> } & GattServer;
  addEventListener: (type: 'gattserverdisconnected', listener: () => void) => void;
  removeEventListener: (type: 'gattserverdisconnected', listener: () => void) => void;
};
type Bluetooth = {
  requestDevice: (opts: {
    acceptAllDevices?: boolean;
    filters?: { services?: string[]; name?: string; namePrefix?: string }[];
    optionalServices?: string[];
  }) => Promise<BtDevice>;
};

const getBluetooth = (): Bluetooth | null => {
  if (typeof navigator === 'undefined') return null;
  const bt = (navigator as unknown as { bluetooth?: Bluetooth }).bluetooth;
  return bt ?? null;
};

export const isWebBluetoothAvailable = (): boolean => getBluetooth() !== null;

export const createWebBleTransport = (): DeviceTransport => {
  const subs = new Set<TransportHandlers>();
  let status: Status = 'disconnected';
  let device: BtDevice | null = null;
  let server: GattServer | null = null;
  let onGattDisconnected: (() => void) | null = null;

  const setStatus = (next: Status) => {
    status = next;
    subs.forEach((h) => h.onStatus(next));
  };

  const emitDevice = (d: DeviceInfo | null) => {
    subs.forEach((h) => h.onDevice(d));
  };

  const currentDeviceInfo = (): DeviceInfo | null =>
    device ? { id: device.id, name: device.name ?? null } : null;

  const teardown = () => {
    if (device && onGattDisconnected) {
      device.removeEventListener('gattserverdisconnected', onGattDisconnected);
    }
    onGattDisconnected = null;
    try {
      if (server?.connected) server.disconnect();
    } catch {
      // Ignore — the browser/device may have already torn down the link.
    }
    server = null;
    device = null;
  };

  const doConnect = async () => {
    const bt = getBluetooth();
    if (!bt) {
      console.warn(
        '[web-ble] navigator.bluetooth is unavailable. Use Chrome/Edge over localhost or HTTPS.',
      );
      setStatus('disconnected');
      return;
    }

    try {
      const dev = await bt.requestDevice({ acceptAllDevices: true, optionalServices: [] });
      device = dev;
      emitDevice(currentDeviceInfo());

      onGattDisconnected = () => {
        teardown();
        emitDevice(null);
        setStatus('disconnected');
      };
      dev.addEventListener('gattserverdisconnected', onGattDisconnected);

      if (!dev.gatt) {
        // Some platforms expose a device with no GATT (rare). Treat the
        // pairing itself as "connected" so the UI shows the device name.
        setStatus('connected');
        return;
      }
      server = await dev.gatt.connect();
      setStatus('connected');
    } catch (err) {
      // User cancelled the picker, or the OS rejected the pairing. Fall
      // back to disconnected silently — the picker dismiss is not an error
      // worth surfacing.
      const message = err instanceof Error ? err.message : String(err);
      console.warn('[web-ble] connect failed:', message);
      teardown();
      emitDevice(null);
      setStatus('disconnected');
    }
  };

  return {
    connect() {
      if (status !== 'disconnected') return;
      setStatus('connecting');
      // Fire-and-forget: status updates flow through the handlers.
      void doConnect();
    },
    disconnect() {
      teardown();
      emitDevice(null);
      if (status !== 'disconnected') setStatus('disconnected');
    },
    subscribe(handlers) {
      subs.add(handlers);
      // Replay current state so a fresh subscriber gets in sync.
      handlers.onStatus(status);
      handlers.onDevice(currentDeviceInfo());
      return () => {
        subs.delete(handlers);
      };
    },
  };
};
