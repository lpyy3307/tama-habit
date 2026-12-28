// The only settings of the website. After a change, run tools/make_site.sh and push.
// Everything written here is public. Never put a phone number or a bank account here.
window.SITE = {
  source: 'https://github.com/lpyy3307/tama-habit',
  donate: {
    fps: '132425513',        // FPS ID, digits only. Shows a QR code for any Hong Kong bank app or wallet.
    payme: '',      // PayMe link, starts with https://payme.hsbc/
    github: '',     // GitHub Sponsors, https://github.com/sponsors/yourname
    coffee: '',     // Ko-fi or Buy Me a Coffee page
  },                // Leave all four empty and the page says "coming soon".
};
