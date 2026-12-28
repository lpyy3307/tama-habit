// site/keep-ticks.js - makes every install button on this website keep the ticks.
// ESP Web Tools asks "Erase device?" before it installs. One wrong click there would delete a child's
// record, so this module answers no, for all buttons, and goes straight to "Do you want to install".
// If a new version of ESP Web Tools ever lacks these methods, its own question with an empty box returns.
import './vendor/esp-web-tools/install-button.js';
import { intoApp, loadFont, pack } from './names.js';
export { loadFont, pack };

customElements.whenDefined('ewt-install-dialog').then(() => {
  const dialog = customElements.get('ewt-install-dialog').prototype;
  const { _startInstall: start, _renderDashboardNoImprov: menu, _renderAskErase: ask } = dialog;
  if (!start || !menu || !ask) return;
  dialog._startInstall = function () { return start.call(this, false); };
  const wait = (d, next) => { queueMicrotask(next); return [undefined, d._renderProgress('One moment'), false]; };
  dialog._renderAskErase = function () { return wait(this, () => this._startInstall()); };
  dialog._renderDashboardNoImprov = function () {
    if (this._installState?.state === 'finished') { setTimeout(() => this._closeDialog()); return menu.call(this); }
    if (this._asked) return menu.call(this);
    this._asked = true;
    return wait(this, () => this._startInstall());
  };
});

// The install files of this website with something of the family's own: names typed on the page, by kind of
// monster, and the record from a backup photo. Returns the address of a manifest for the install button.
export async function manifestWith({ names = [], nvsImage, title }) {
  const at = new URL('install/manifest.json', import.meta.url), get = async (u) => { const r = await fetch(u); if (!r.ok) throw new Error('The install files are not here.'); return r; };
  const manifest = await (await get(at)).json(), [build] = manifest.builds;
  for (const p of build.parts) p.path = new URL(p.path, at).href;
  const part = (offset) => build.parts.find((p) => p.offset === offset), read = async (p) => new Uint8Array(await (await get(p.path)).arrayBuffer());
  if (names.some(Boolean)) {
    const app = part(0x10000);
    app.path = URL.createObjectURL(new Blob([await intoApp(await read(app), pack(names, await loadFont()))]));
  }
  if (nvsImage) {
    const { offset, bytes } = nvsImage(await read(part(0x8000)));
    build.parts.push({ path: URL.createObjectURL(new Blob([bytes])), offset });   // last: a cut-off install leaves the old ticks alone
  }
  manifest.name = title;
  return URL.createObjectURL(new Blob([JSON.stringify(manifest)], { type: 'application/json' }));
}
