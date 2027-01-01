// SPDX-License-Identifier: GPL-3.0-only
// offline tests of the Car View package using the Apps Manager filesystem transport
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { test } = require('node:test');
const { FakeHeadUnit } = require('#tools/fake-head-unit');
const { elf } = require('#tools/fake-payload');
const { helper, logger, zip } = require('#tools/fake-sport');
const app = require('../descriptor');
const PERFORMANCE = '/var/opt/hmi/data/rw/Plugins/BoostSport';
const { DIRECTORY, LIBRARY, LOGS, MANIFEST, PAYLOAD, managedPath } = require('../paths');
const { stage } = require('../stage');
const quiet = () => {};
const IMAGES = 'CarPicture_ALL_Images.zip';
const TEXTS = 'CarPicture_ALL_Texts.zip';
const XML = 'CarPicture.xml';
const library = (imports = ['app_export', 'core_export']) => Buffer.concat([elf(['pluginAppInfo'], imports),
  Buffer.from('CarPicture\0/fs/ram3/car-picture-want\0_ZN3bmw9PluginApp11updateModelEjRKNS_7ImageIDE\0')]);

function imageArchive() {
  const images = {};
  for (let id = 55000; id <= 55089; ++id) images[id + '.png'] = Buffer.from('89504e470d0a1a0a', 'hex');
  return zip(images);
}

async function setup(t) {
  const root = await fs.mkdtemp(join(tmpdir(), 'car-picture-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const unit = new FakeHeadUnit(join(root, 'unit'));
  await unit.seed();
  await fs.writeFile(join(root, TEXTS), zip({ 'de.txt': '100000=de\n1=Car View\n2=Car View\n3=Car View\n' }));
  await fs.copyFile(join(__dirname, '../../page', MANIFEST), join(root, MANIFEST));
  const xml = '<pluginApps><pluginApp text="Car View">' +
    '<imageIdModel id="200" imageId="55000"/>' +
    '<imageIdModel id="224" imageId="55053"/>' +
    '<image id="300" model="200"></image>' +
    '<hmiState id="853"></hmiState>' +
    '</pluginApp></pluginApps>';
  await fs.writeFile(join(root, XML), xml);
  await fs.writeFile(join(root, IMAGES), imageArchive());
  await fs.writeFile(join(root, 'nbt_log'), logger());
  await fs.writeFile(join(root, LIBRARY), library());
  await fs.writeFile(join(root, 'symbols.txt'), 'libAppFramework.A.so app_export\nlibCoreFramework.A.so core_export\n');
  const target = join(root, 'staged');
  await stage(root, target);
  assert.deepEqual((await fs.readdir(target)).sort(), [...PAYLOAD, 'symbols.txt'].sort());
  const { providers, files, style } = await app.loadPayload(target, true);
  assert.equal(style, 'basic');
  const remote = app.remote(unit);
  const install = () => app.install(remote, providers, files, quiet);
  return { root, directory: unit.path(DIRECTORY), unit, remote, install, files };
}

test('six files in its own folder without a diagnostic reader', async t => {
  const { directory, unit, install, files, remote } = await setup(t);
  assert.equal(app.fileCount, 6);
  assert.notEqual(DIRECTORY, PERFORMANCE);
  await install();
  assert.deepEqual((await fs.readdir(directory)).sort(), [...PAYLOAD, 'armed'].sort());
  for (const name of PAYLOAD) assert.deepEqual(await fs.readFile(join(directory, name)), files[name]);
  assert.ok(unit.sent.some(c => c.startsWith("chmod 0755 '" + managedPath('nbt_log') + ".tmp'")));
  assert.ok(unit.sent.every(c => !/--once|LD_LIBRARY_PATH|boost-sport|BoostSport/.test(c)));
  await app.uninstall(remote, quiet);
  await assert.rejects(fs.stat(directory), { code: 'ENOENT' });
});

test('wrong app files and extra reader binary are refused before any command', async t => {
  const { unit, install, files } = await setup(t);
  const good = { ...files };
  const edited = (name, from, to) => [name, Buffer.from(good[name].toString().replace(from, to))];
  const wrong = [
    [LIBRARY, Buffer.from(good[LIBRARY].toString('latin1').replace('car-picture', 'boost-sport'), 'latin1')],
    edited(MANIFEST, '<id>235</id>', '<id>216</id>'),
    edited(XML, 'text="Car View"', 'text="Performance"'),
    [TEXTS, zip({ 'de.txt': '100000=de\n1=Performance\n2=Boost\n' })],
    [IMAGES, zip({ '55000.png': '' })],
  ];
  for (const [name, data] of wrong) {
    files[name] = data;
    await assert.rejects(install(), /is not a Car View file|is damaged/);
    files[name] = good[name];
  }
  files.nbt_sport = helper();
  await assert.rejects(install(), /Unexpected Sport payload files/);
  assert.deepEqual(unit.sent, []);
});

test('logs match ram_files.h paths', async t => {
  const { root, remote, unit } = await setup(t);
  const header = await fs.readFile(join(__dirname, '../../ram_files.h'), 'utf8');
  for (const path of [LOGS.LOG, LOGS.READER]) assert.ok(header.includes('"' + path + '"'));
  for (const path of [LOGS.LOG, LOGS.READER]) {
    await fs.writeFile(unit.path(path), path);
    await app.saveLogs(remote, root, quiet);
    assert.equal(await fs.readFile(join(root, path.split('/').pop()), 'utf8'), path);
  }
});
