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

import type {
  DeviceInfo,
  DeviceMessage,
  DeviceTransport,
  Status,
  TransportHandlers,
  WeightSlot,
} from './types';

// Gramm BLE protocol (see docs/BLE_PROTOCOL.md).
const GRAMM_SERVICE_UUID = '12345678-1234-1234-1234-123456789012';
const WEIGHTS_CHAR_UUID = '12345678-1234-1234-1234-123456789013';
const LOADCELL_CHAR_UUID = '12345678-1234-1234-1234-123456789016';
const BUTTON_CHAR_UUID = '12345678-1234-1234-1234-123456789017';
const MIC_CHAR_UUID = '12345678-1234-1234-1234-123456789018';
const SLOT_INDEX: Record<WeightSlot, number> = { empty: 0, cup: 1, full: 2 };

// Minimal local Web Bluetooth typings — enough for what we touch here. The
// full surface lives in `@types/web-bluetooth`; we keep these inline so the
// file is self-contained and we don't add a dep just for one transport.
type BtCharacteristicEventTarget = {
  value?: DataView;
};
type BtCharacteristicEvent = { target: BtCharacteristicEventTarget };
type BtCharacteristicListener = (event: BtCharacteristicEvent) => void;
type BtCharacteristic = {
  uuid: string;
  readValue: () => Promise<DataView>;
  writeValue: (value: BufferSource) => Promise<void>;
  startNotifications: () => Promise<BtCharacteristic>;
  stopNotifications: () => Promise<BtCharacteristic>;
  addEventListener: (
    type: 'characteristicvaluechanged',
    listener: BtCharacteristicListener,
  ) => void;
  removeEventListener: (
    type: 'characteristicvaluechanged',
    listener: BtCharacteristicListener,
  ) => void;
};
type BtService = {
  getCharacteristic: (uuid: string) => Promise<BtCharacteristic>;
  getCharacteristics: () => Promise<BtCharacteristic[]>;
};
type GattServer = {
  connected: boolean;
  disconnect: () => void;
  getPrimaryService: (uuid: string) => Promise<BtService>;
};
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
  let weightsChar: BtCharacteristic | null = null;
  let onGattDisconnected: (() => void) | null = null;
  let notifySubs: { char: BtCharacteristic; listener: BtCharacteristicListener }[] = [];

  const setStatus = (next: Status) => {
    status = next;
    subs.forEach((h) => h.onStatus(next));
  };

  const emitDevice = (d: DeviceInfo | null) => {
    subs.forEach((h) => h.onDevice(d));
  };

  const emitMessage = (msg: DeviceMessage) => {
    subs.forEach((h) => h.onMessage(msg));
  };

  const currentDeviceInfo = (): DeviceInfo | null =>
    device ? { id: device.id, name: device.name ?? null } : null;

  const teardown = () => {
    for (const { char, listener } of notifySubs) {
      try {
        char.removeEventListener('characteristicvaluechanged', listener);
      } catch {
        // Ignore — characteristic may already be gone.
      }
      // Best-effort stop; device may already be disconnected.
      void char.stopNotifications().catch(() => {});
    }
    notifySubs = [];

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
    weightsChar = null;
  };

  const subscribeNotify = async (
    service: BtService,
    uuid: string,
    parse: (view: DataView) => DeviceMessage['value'] | undefined,
    type: DeviceMessage['type'],
  ) => {
    try {
      const char = await service.getCharacteristic(uuid);
      const listener: BtCharacteristicListener = (event) => {
        const view = event.target.value;
        if (!view) return;
        const value = parse(view);
        if (value === undefined) return;
        emitMessage({ ts: Date.now(), type, value });
      };
      char.addEventListener('characteristicvaluechanged', listener);
      await char.startNotifications();
      notifySubs.push({ char, listener });
    } catch (err) {
      const message = err instanceof Error ? err.message : String(err);
      console.warn(`[web-ble] notify subscribe failed for ${type} (${uuid}):`, message);
    }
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
      const dev = await bt.requestDevice({
        acceptAllDevices: true,
        optionalServices: [GRAMM_SERVICE_UUID],
      });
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

      // Try to resolve the Weights characteristic. If the picked device
      // isn't a Gramm, this throws — we still report `connected` so the UI
      // works; `resetWeight` will warn when invoked.
      try {
        const service = await server.getPrimaryService(GRAMM_SERVICE_UUID);

        // Diagnostic: dump every characteristic the browser thinks the
        // service exposes. If …019 is missing here, either the firmware
        // wasn't re-flashed or Chrome is serving a stale GATT cache.
        try {
          const allChars = await service.getCharacteristics();
          console.log(
            '[web-ble] Gramm service characteristics seen by browser:',
            allChars.map((c) => c.uuid),
          );
        } catch (err) {
          console.warn('[web-ble] getCharacteristics() failed:', err);
        }

        weightsChar = await service.getCharacteristic(WEIGHTS_CHAR_UUID);

        await subscribeNotify(
          service,
          LOADCELL_CHAR_UUID,
          (view) => (view.byteLength >= 4 ? view.getFloat32(0, true) : undefined),
          'loadcell',
        );
        await subscribeNotify(
          service,
          BUTTON_CHAR_UUID,
          (view) => (view.byteLength >= 1 ? view.getUint8(0) !== 0 : undefined),
          'button',
        );
        await subscribeNotify(
          service,
          MIC_CHAR_UUID,
          (view) => (view.byteLength >= 1 ? view.getUint8(0) : undefined),
          'mic',
        );
      } catch (err) {
        const message = err instanceof Error ? err.message : String(err);
        console.warn('[web-ble] Gramm Weights characteristic unavailable:', message);
        weightsChar = null;
      }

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
    resetAllWeights() {
      void doResetAll();
    },
    saveWeightSlot(slot: WeightSlot) {
      void doSaveWeightSlot(slot);
    },
  };

  async function doResetAll() {
    if (!weightsChar) {
      console.warn('[web-ble] resetAllWeights: weights characteristic unavailable');
      return;
    }
    try {
      // Single write of 12 zero bytes — three little-endian float32s, all 0.
      const buf = new ArrayBuffer(12);
      await weightsChar.writeValue(buf);
      console.log('[web-ble] resetAllWeights wrote 12 zero bytes');
    } catch (err) {
      const message = err instanceof Error ? err.message : String(err);
      console.warn('[web-ble] resetAllWeights failed:', message);
    }
  }

  async function doSaveWeightSlot(slot: WeightSlot) {
    // Save commands ride on the Weights characteristic to avoid the ESP32
    // BLE attribute-handle limit that was silently dropping a dedicated
    // SaveSlot char. Firmware discriminates by payload length: a 1-byte
    // write means "Save slot N" (0=empty, 1=cup, 2=cup+toothbrush); a
    // 12-byte write is a full three-float weights set.
    if (!weightsChar) {
      console.warn('[web-ble] saveWeightSlot: weights characteristic unavailable');
      return;
    }
    try {
      const buf = new Uint8Array([SLOT_INDEX[slot]]);
      await weightsChar.writeValue(buf);
      console.log('[web-ble] saveWeightSlot wrote', slot, '(byte', SLOT_INDEX[slot], ')');
    } catch (err) {
      const message = err instanceof Error ? err.message : String(err);
      console.warn('[web-ble] saveWeightSlot failed:', message);
    }
  }
};
