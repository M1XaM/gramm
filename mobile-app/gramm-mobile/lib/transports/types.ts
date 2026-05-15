/**
 * Contract for anything that can deliver live device readings to the UI.
 *
 * The mobile UI (Connection screen + Dev Console) only ever sees this shape.
 * Swapping mock → BLE → anything else is a one-line change in
 * `lib/transports/index.ts` — no UI or hook changes needed.
 */

export type Status = 'disconnected' | 'connecting' | 'connected';

export type DeviceMessage = {
  /** Local receipt time in ms since epoch. */
  ts: number;
  type: 'battery' | 'loadcell' | 'button' | 'mic';
  value: number | boolean;
};

export type DeviceInfo = {
  /** Stable identifier from the transport (BLE device id, mock string, etc.). */
  id: string;
  name: string | null;
};

export type TransportHandlers = {
  onStatus: (s: Status) => void;
  onMessage: (m: DeviceMessage) => void;
  onDevice: (d: DeviceInfo | null) => void;
};

/** Slot within the 12-byte Weights characteristic (see docs/BLE_PROTOCOL.md). */
export type WeightSlot = 'empty' | 'cup' | 'full';

export interface DeviceTransport {
  connect(): void;
  disconnect(): void;
  /** Subscribe to status + message + device events. Returns an unsubscribe fn. */
  subscribe(handlers: TransportHandlers): () => void;
  /** Zero all three weight slots in a single write. No-op if not connected. */
  resetAllWeights(): void;
  /**
   * Fire a "save this slot now" event. The firmware reads its current load
   * cell value when the write arrives and stores it in the chosen slot.
   * No-op if not connected.
   */
  saveWeightSlot(slot: WeightSlot): void;
}
