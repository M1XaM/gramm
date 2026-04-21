/** @type {import('tailwindcss').Config} */
module.exports = {
  content: [
    './app/**/*.{ts,tsx}',
    './components/**/*.{ts,tsx}',
  ],
  presets: [require('nativewind/preset')],
  darkMode: 'class',
  theme: {
    extend: {
      // Material Design 3 palette.
      // `-dark` suffixes are the dark-mode counterparts, paired with `dark:`
      // class prefixes at the call site (e.g. bg-surface dark:bg-surface-dark).
      // Keep in sync with Colors.light / Colors.dark in constants/theme.ts.
      colors: {
        primary: '#6750A4',
        'primary-dark': '#D0BCFF',
        'on-primary': '#FFFFFF',
        'on-primary-dark': '#381E72',

        secondary: '#625B71',
        'secondary-dark': '#CCC2DC',

        background: '#FEF7FF',
        'background-dark': '#141218',

        surface: '#FFFFFF',
        'surface-dark': '#1D1B20',
        'surface-container': '#F3EDF7',
        'surface-container-dark': '#211F26',

        'on-surface': '#1D1B20',
        'on-surface-dark': '#E6E0E9',
        'on-surface-muted': '#49454F',
        'on-surface-muted-dark': '#CAC4D0',

        outline: '#79747E',
        'outline-dark': '#938F99',

        // Brushing duration buckets (used by DayCircle in a later task).
        'brush-none': '#E7E0EC',
        'brush-short': '#F2B8B5',
        'brush-ok': '#FFD8A8',
        'brush-good': '#A3D9A5',
        'brush-great': '#6750A4',
      },
      borderRadius: {
        'md3-sm': '8px',
        'md3-md': '12px',
        'md3-lg': '16px',
        'md3-xl': '28px',
      },
    },
  },
  plugins: [],
};
