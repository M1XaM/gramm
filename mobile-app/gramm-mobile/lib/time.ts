/**
 * Short relative-time formatter. "Just now" for <60s, "Xm ago" up to an hour,
 * "Xh ago" up to a day, otherwise a locale date.
 */
export const formatRelative = (when: Date | null, now: Date = new Date()): string => {
  if (when === null) return 'Never';
  const deltaMs = now.getTime() - when.getTime();
  if (deltaMs < 0) return 'Just now';

  const sec = Math.floor(deltaMs / 1000);
  if (sec < 60) return 'Just now';

  const min = Math.floor(sec / 60);
  if (min < 60) return `${min}m ago`;

  const hr = Math.floor(min / 60);
  if (hr < 24) return `${hr}h ago`;

  return when.toLocaleDateString();
};
