// SPDX-License-Identifier: GPL-3.0-only
// stage the AirPlay payload and its symbol map for Apps Manager
const { spawnSync } = require('node:child_process');
const { resolve } = require('node:path');

const root = resolve(__dirname, '../../..');
const stage = resolve(root, 'manager/tools/stage_payload.js');
const page = resolve(root, 'build/airplay/page');

if (require.main === module) {
  const result = spawnSync(process.execPath, [stage, 'airplay', page], { cwd: root, stdio: 'inherit' });
  process.exitCode = result.status ?? 1;
}
