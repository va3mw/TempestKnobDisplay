#pragma once
#include <Arduino.h>

// The settings page. It loads the readings and their units from /api/units.
static const char WEB_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Tempest Knob Display</title>
<style>
  :root { --bg:#fbfaf7; --surface:#fff; --text:#1f1e1b; --muted:#5f5e5a; --border:#d5d2c8; --accent:#0f6e56; --bad:#a32d2d; }
  @media (prefers-color-scheme: dark) {
    :root { --bg:#141413; --surface:#1d1d1b; --text:#f1efe8; --muted:#b4b2a9; --border:#444441; --accent:#5dcaa5; --bad:#f09595; }
  }
  * { box-sizing: border-box; }
  body { margin:0; background:var(--bg); color:var(--text); font:16px/1.5 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif; }
  main { max-width:560px; margin:0 auto; padding:24px 16px 48px; }
  h1 { font-size:26px; margin:0 0 4px; }
  p { margin:0 0 16px; color:var(--muted); }
  .presets { display:flex; flex-wrap:wrap; gap:8px; margin-bottom:16px; }
  button { font:inherit; min-height:44px; padding:8px 16px; border-radius:8px; border:1px solid var(--border); background:var(--surface); color:var(--text); cursor:pointer; }
  button.save { background:var(--accent); border-color:var(--accent); color:var(--bg); font-weight:600; }
  button:disabled { opacity:.5; cursor:default; }
  .row { display:grid; grid-template-columns:1fr auto 170px; gap:12px; align-items:center; padding:8px 0; border-bottom:1px solid var(--border); }
  .now { color:var(--muted); font-variant-numeric:tabular-nums; }
  select { font:inherit; width:100%; min-height:44px; padding:6px 8px; border-radius:8px; border:1px solid var(--border); background:var(--surface); color:var(--text); }
  .foot { display:flex; gap:14px; align-items:center; margin-top:20px; }
  .bad { color:var(--bad); }
  @media (max-width:420px) { .row { grid-template-columns:1fr auto 130px; gap:8px; } }
</style>
</head>
<body>
<main>
  <h1>Tempest Knob Display</h1>
  <p>Choose the unit for each reading. Start from a preset if you like, then change any of them.</p>
  <div class="presets">
    <button type="button" data-p="metric">Metric</button>
    <button type="button" data-p="imperial">British / US (imperial)</button>
    <button type="button" data-p="uk">UK mix</button>
  </div>
  <form id="f">
    <div id="rows"></div>
    <div class="foot">
      <button class="save" id="save" disabled>Save</button>
      <span id="msg" role="status">Loading…</span>
    </div>
  </form>
</main>
<script>
const PRESETS = {
  metric:   {temp:'C', feels:'C', dew:'C', wind:'kmh', gust:'kmh', pressure:'hPa', trend:'hPa', rain:'mm', rainrate:'mm', strike:'km'},
  imperial: {temp:'F', feels:'F', dew:'F', wind:'mph', gust:'mph', pressure:'inHg', trend:'inHg', rain:'in', rainrate:'in', strike:'mi'},
  uk:       {temp:'C', feels:'C', dew:'C', wind:'mph', gust:'mph', pressure:'mb', trend:'mb', rain:'mm', rainrate:'mm', strike:'mi'}
};
const $ = id => document.getElementById(id);
function say(text, bad) { $('msg').textContent = text; $('msg').className = bad ? 'bad' : ''; }
function show(data) {
  $('rows').textContent = '';
  for (const r of data.readings) {
    const row = document.createElement('div'); row.className = 'row';
    const label = document.createElement('label'); label.textContent = r.name; label.htmlFor = 'u-' + r.key;
    const now = document.createElement('span'); now.className = 'now'; now.textContent = r.now ?? '--';
    const sel = document.createElement('select'); sel.id = 'u-' + r.key; sel.name = r.key;
    for (const u of r.units) sel.add(new Option(u.name, u.id, false, u.id === r.unit));
    // The number belongs to the saved unit, so hide it while another is picked.
    sel.onchange = () => { now.style.visibility = sel.value === r.unit ? '' : 'hidden'; say('Not saved yet'); };
    row.append(label, now, sel); $('rows').append(row);
  }
  $('save').disabled = false;
}
async function call(opts) {
  const res = await fetch('/api/units', opts);
  if (!res.ok) throw new Error(await res.text());
  return res.json();
}
document.querySelectorAll('[data-p]').forEach(b => b.onclick = () => {
  for (const [key, unit] of Object.entries(PRESETS[b.dataset.p])) {
    const sel = $('u-' + key);
    if (sel) { sel.value = unit; sel.onchange(); }
  }
});
$('f').onsubmit = async e => {
  e.preventDefault();
  $('save').disabled = true; say('Saving…');
  try { show(await call({method:'POST', body:new URLSearchParams(new FormData($('f')))})); say('Saved'); }
  catch (err) { say('Could not save: ' + err.message, true); }
  $('save').disabled = false;
};
call().then(d => { show(d); say(''); }).catch(() => say('Could not reach the display. Reload to try again.', true));
</script>
</body>
</html>
)HTML";
