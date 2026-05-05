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

export type TransportHandlers = {
  onStatus: (s: Status) => void;
  onMessage: (m: DeviceMessage) => void;
};

export interface DeviceTransport {
  connect(): void;
  disconnect(): void;
  /** Subscribe to status + message events. Returns an unsubscribe fn. */
  subscribe(handlers: TransportHandlers): () => void;
}
