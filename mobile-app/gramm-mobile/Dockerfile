# syntax=docker/dockerfile:1.7
# Expo web dev server. Native iOS/Android builds need device/simulator access
# and are not run inside this container — use `npm run ios|android` on the host.
FROM node:20-alpine

# Tools Metro/Expo expect at runtime
RUN apk add --no-cache bash git libc6-compat

WORKDIR /app

# File-watching through bind mounts on Windows/macOS needs polling
ENV CHOKIDAR_USEPOLLING=1 \
    WATCHPACK_POLLING=true \
    EXPO_NO_TELEMETRY=1

COPY package.json package-lock.json ./
RUN npm ci

COPY . .

# 8081 = Metro / web bundler, 19000-19002 = Expo CLI dev tools
EXPOSE 8081 19000 19001 19002

CMD ["npx", "expo", "start", "--web", "--port", "8081", "--host", "lan"]
