// SPDX-License-Identifier: GPL-3.0-only
// Car View page files without a diagnostic reader
const { sportPaths } = require('#nbt/sport-page');

module.exports = sportPaths('CarPicture', 'car-picture', { reader: false });
