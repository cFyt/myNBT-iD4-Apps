// SPDX-License-Identifier: GPL-3.0-only
// identity checks for the Car View payload
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Car View"', '</pluginApps>'];
const styles = {
  basic: {
    marks: ['<imageIdModel id="200" imageId="55000"', '<image id="300" model="200">',
      '<imageIdModel id="224" imageId="55053"', '<hmiState id="853"'],
    ranges: [[55000, 55089]],
  },
};
const validateIdentity = sportIdentity(paths, { label: 'a Car View', etch: '235', page, menu: 'Car View', styles });

module.exports = { validateIdentity };
