import { Text, View } from 'react-native';

export type BrushBucket = 'none' | 'short' | 'ok' | 'good' | 'great';

/**
 * Maps a brushing duration (seconds) to a color bucket. `undefined` means the
 * session was never recorded — treated as "none" (empty).
 *
 * Thresholds follow the ADA recommendation of 2 minutes:
 *   <  30s → short (barely brushed)
 *   <  60s → ok    (too short)
 *   <  90s → good  (getting there)
 *   < 120s → great (near target)
 *   ≥ 120s → great (hit the target)
 */
export const bucketFor = (seconds: number | undefined): BrushBucket => {
  if (seconds === undefined || seconds <= 0) return 'none';
  if (seconds < 30) return 'short';
  if (seconds < 60) return 'ok';
  if (seconds < 90) return 'good';
  return 'great';
};

// Use concrete classes (not template-interpolated) so tailwind's JIT picks them up.
const bgByBucket: Record<BrushBucket, string> = {
  none: 'bg-brush-none',
  short: 'bg-brush-short',
  ok: 'bg-brush-ok',
  good: 'bg-brush-good',
  great: 'bg-brush-great',
};

type DayCircleProps = {
  /** Seconds brushed in the morning. Undefined = no session recorded. */
  morningSeconds?: number;
  /** Seconds brushed in the evening. Undefined = no session recorded. */
  eveningSeconds?: number;
  /** Day-of-month label to draw in the center. */
  label?: number | string;
  /** Pixel diameter of the circle. Default 40. */
  size?: number;
};

/**
 * A day indicator: a circle split vertically into a left (morning) half and a
 * right (evening) half, each tinted by brushing duration.
 */
export const DayCircle = ({
  morningSeconds,
  eveningSeconds,
  label,
  size = 40,
}: DayCircleProps) => {
  const morningBg = bgByBucket[bucketFor(morningSeconds)];
  const eveningBg = bgByBucket[bucketFor(eveningSeconds)];

  return (
    <View
      style={{ width: size, height: size, borderRadius: size / 2 }}
      className="overflow-hidden flex-row items-center justify-center"
    >
      <View className={`absolute left-0 top-0 bottom-0 w-1/2 ${morningBg}`} />
      <View className={`absolute right-0 top-0 bottom-0 w-1/2 ${eveningBg}`} />
      {label !== undefined && (
        <Text
          className="font-semibold text-on-surface dark:text-on-surface-dark"
          style={{ fontSize: Math.max(10, size * 0.32) }}
        >
          {label}
        </Text>
      )}
    </View>
  );
};
