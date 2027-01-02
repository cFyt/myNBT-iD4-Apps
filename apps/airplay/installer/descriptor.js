// SPDX-License-Identifier: GPL-3.0-only
// Apps Manager operations and payload checks for AirPlay
const { InstallError } = require('#nbt/errors');
const { dynamicSymbols } = require('#nbt/elf-symbols');
const { pageCommands } = require('#nbt/page-commands');
const { PageRemote } = require('#nbt/page-remote');
const { loadPayload: loadPage } = require('#nbt/page-payload');
const operations = require('#nbt/page-install');
const { LOGGER } = require('#nbt/page-logs');
const { validateHelpers } = require('#nbt/qnx-program');
const diagnostics = require('./diagnostics');
const paths = require('./paths');

const commands = pageCommands(paths);

function validatePayload(files, providers) {
  if (Object.keys(files).length !== paths.PAYLOAD.length) throw new InstallError('Unexpected AirPlay payload files');
  for (const name of paths.PAYLOAD) {
    if (!Object.hasOwn(files, name) || !Buffer.isBuffer(files[name]) || !files[name].length) {
      throw new InstallError('Missing or empty AirPlay payload file: ' + name);
    }
  }
  validateHelpers(files, {
    [LOGGER]: { libraries: ['libc.so.3'], imports: ['shm_open', 'statvfs'], marks: ['session-%d%s.log\0'] },
    [paths.RECEIVER]: {
      libraries: ['libsocket.so.3', 'libm.so.2', 'libc.so.3'],
      imports: ['dlopen', 'dlsym', 'clock_gettime'],
      marks: ['BMW NBT AirPlay\0', 'input_multich_0\0'],
    },
  });
  const xml = files['AirPlay.xml'].toString('utf8');
  if (!xml.includes('applicationType="Multimedia"') || !xml.includes('text="AirPlay"')) {
    throw new InstallError('Invalid AirPlay.xml: expected Multimedia AirPlay entry');
  }
  const manifest = files[paths.MANIFEST].toString('utf8');
  if (!manifest.includes('<name>AirPlay</name>') || !manifest.includes('<id>236</id>')) {
    throw new InstallError('Invalid AirPlay.manifest: expected AirPlay connector 236');
  }
  const allowed = [...paths.HMI_LIBS, ...paths.RUNTIME_LIBS];
  try {
    const { imports, exports } = dynamicSymbols(files[paths.LIBRARY]);
    if (!exports.has('pluginAppInfo') || imports.size !== providers.size ||
        [...imports].some(name => !allowed.includes(providers.get(name)))) {
      throw new Error('plugin entry point or symbol map mismatch');
    }
  } catch (error) {
    throw new InstallError('Invalid ' + paths.LIBRARY + ': ' + error.message);
  }
}

async function loadPayload(directory, install = false) {
  const payload = await loadPage(paths, directory, install);
  if (install) validatePayload(payload.files, payload.providers);
  return payload;
}

class AirPlayRemote extends PageRemote {
  constructor(transport) {
    super(transport, paths, command => commands.has(command));
  }

  async resetProofs() {
    for (const name of paths.PROOFS) await this.remove(name);
  }
}

module.exports = {
  fileCount: paths.PAYLOAD.length,
  remote: transport => new AirPlayRemote(transport),
  loadPayload,
  validatePayload,
  ...operations,
  ...diagnostics,
};
