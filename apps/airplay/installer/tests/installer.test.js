// SPDX-License-Identifier: GPL-3.0-only
// AirPlay Apps Manager discovery and payload validation checks
const assert = require('node:assert/strict');
const { resolve } = require('node:path');
const test = require('node:test');
const { discoverApps } = require('#main/apps');
const { loadPayload } = require('../descriptor');
const paths = require('../paths');

const root = resolve(__dirname, '../../../..');

test('Apps Manager discovers AirPlay with Multimedia metadata', () => {
  const entry = discoverApps(root).get('airplay');
  assert.ok(entry, 'airplay app not discovered');
  assert.equal(entry.name, 'AirPlay');
  assert.equal(entry.fileCount, paths.PAYLOAD.length);
  assert.equal(typeof entry.install, 'function');
  assert.equal(typeof entry.uninstall, 'function');
  assert.equal(typeof entry.status, 'function');
  assert.equal(typeof entry.validatePayload, 'function');
});

test('AirPlay payload paths include receiver, logger and settings', () => {
  assert.equal(paths.NAME, 'AirPlay');
  assert.ok(paths.PAYLOAD.includes('libAirPlay.so'));
  assert.ok(paths.PAYLOAD.includes('AirPlay.xml'));
  assert.ok(paths.PAYLOAD.includes('AirPlay.manifest'));
  assert.ok(paths.PAYLOAD.includes('nbt_airplay'));
  assert.ok(paths.PAYLOAD.includes('nbt_log'));
  assert.ok(paths.WRITABLE.includes('settings.conf'));
});

test('loadPayload validates built AirPlay payload when present', async t => {
  const dir = resolve(root, 'build/airplay/page/payload');
  const fs = require('node:fs');
  if (!fs.existsSync(dir)) return t.skip('AirPlay payload not built yet');
  const pack = await loadPayload(dir, true);
  assert.ok(pack.files['libAirPlay.so'].length > 0);
  assert.ok(pack.files['nbt_airplay'].length > 0);
});
