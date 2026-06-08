import { LinearGradient } from 'expo-linear-gradient';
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

// Hex values mirror the `brush-*` colors in tailwind.config.js — kept here
// because the diagonal split is painted with a gradient (which needs real
// colors, not tailwind classes). Keep the two in sync.
const colorByBucket: Record<BrushBucket, string> = {
  none: '#37486B',
  short: '#D33648',
  ok: '#F2B01E',
  good: '#FFD23F',
  great: '#08C291',
};

// Slight transparency on the fill so the centered day number stays readable.
const FILL_OPACITY = 0.85;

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
 * A day indicator: a circle split DIAGONALLY into a top-left (morning) half and
 * a bottom-right (evening) half, each tinted by brushing duration. The hard
 * color stop at 0.5 along the top-left→bottom-right gradient makes a crisp
 * diagonal edge (running bottom-left → top-right).
 */
export const DayCircle = ({
  morningSeconds,
  eveningSeconds,
  label,
  size = 40,
}: DayCircleProps) => {
  const morning = colorByBucket[bucketFor(morningSeconds)];
  const evening = colorByBucket[bucketFor(eveningSeconds)];

  return (
    <View
      style={{ width: size, height: size, borderRadius: size / 2 }}
      className="overflow-hidden items-center justify-center"
    >
      <LinearGradient
        colors={[morning, morning, evening, evening]}
        locations={[0, 0.5, 0.5, 1]}
        start={{ x: 0, y: 0 }}
        end={{ x: 1, y: 1 }}
        style={{ position: 'absolute', left: 0, top: 0, right: 0, bottom: 0, opacity: FILL_OPACITY }}
      />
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
