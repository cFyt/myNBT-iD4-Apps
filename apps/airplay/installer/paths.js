// SPDX-License-Identifier: GPL-3.0-only
// managed files for the AirPlay Multimedia page and its receiver binary
const { pagePaths } = require('#nbt/page-paths');

const RECEIVER = 'nbt_airplay';
const SETTINGS = 'settings.conf';
const page = pagePaths('AirPlay', 'airplay', { programs: [RECEIVER], settings: [SETTINGS] });
const PROOFS = ['proven', 'proven.tmp'];
page.FLAGS.push('proven');
page.MANAGED.push(...PROOFS);

module.exports = { ...page, PROOFS, RECEIVER, SETTINGS };
