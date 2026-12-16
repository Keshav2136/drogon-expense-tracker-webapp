#pragma once
// Embedded web UI: a single HTML page (inline CSS/JS) served by Drogon
// at GET /. The page calls the existing JSON API with fetch(); the API
// endpoints are unchanged. No external assets, so no static-file setup.
namespace webui {
inline const char* indexHtml() {
    return R"HTML(<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Expense Tracker</title>
<style>*{box-sizing:border-box}body{font-family:system-ui,sans-serif;max-width:860px;margin:2rem auto;padding:0 1rem;color:#1a1a2e;background:#f7f7fa}h1{margin-bottom:.2rem}.sub{color:#555;margin-top:0}form,.card{background:#fff;border:1px solid #ddd;border-radius:10px;padding:1rem;margin:1rem 0}label{display:block;font-size:.85rem;font-weight:600;margin:.6rem 0 .2rem}input,textarea,select{width:100%;padding:.55rem;border:1px solid #bbb;border-radius:6px;font:inherit}button{background:#2456c8;color:#fff;border:0;border-radius:6px;padding:.55rem 1rem;cursor:pointer;margin:.6rem .4rem 0 0}button.secondary{background:#e8eaf2;color:#1a1a2e}button.danger{background:#b3261e}.row{display:flex;gap:.6rem;flex-wrap:wrap}.row>*{flex:1}.meta{color:#666;font-size:.85rem}#msg{min-height:1.2em;color:#2456c8}code{background:#eef;padding:.1rem .3rem;border-radius:4px}table{width:100%;border-collapse:collapse}td,th{padding:.45rem;border-bottom:1px solid #eee;text-align:left}</style></head><body><h1>Expense Tracker</h1><p class="sub">Web UI over the JSON API at <code>/expenses</code> and <code>/summary</code>. Amounts are stored as integer cents.</p>
<p id="msg" role="status"></p><form id="f"><div class="row"><label>Title<input id="title" required maxlength="200"></label>
<label>Category<input id="category" required maxlength="50" placeholder="food"></label></div>
<div class="row"><label>Amount (major units, e.g. 1250.50)<input id="amount" type="number" min="0.01" step="0.01" required></label>
<label>Date<input id="date" type="date" required></label></div>
<button type="submit">Add expense</button></form>
<form id="filter"><div class="row"><label>Category<input id="fcat"></label>
<label>Month<input id="fmonth" type="month"></label></div><button type="submit">Filter</button></form>
<div class="card" id="summary">Summary loading...</div><div id="list"></div><script>const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));const msg=t=>document.getElementById('msg').textContent=t;async function api(p,o){o=o||{};o.headers=Object.assign({},o.headers);const k=localStorage.getItem('appApiKey');if(k)o.headers['X-Api-Key']=k;const r=await fetch(p,o);if(r.status===401){const entered=prompt('API key required');if(entered){localStorage.setItem('appApiKey',entered);return api(p,o);}}const d=await r.json().catch(()=>({}));if(!r.ok)throw new Error(d.error||('HTTP '+r.status));return d;}date.value=new Date().toISOString().slice(0,10);const fmt=c=>(c/100).toFixed(2);
async function load(){const q=new URLSearchParams();if(fcat.value)q.set('category',fcat.value);if(fmonth.value)q.set('month',fmonth.value);
const items=await api('/expenses?'+q);const s=await api('/summary'+(fmonth.value?('?month='+fmonth.value):''));
summary.innerHTML='<strong>Total:</strong> '+fmt(s.totalCents)+'<br>'+Object.entries(s.byCategory||{}).map(([k,v])=>esc(k)+': '+fmt(v)).join('<br>');
list.innerHTML=items.length?`<div class="card"><table><tr><th>Date</th><th>Title</th><th>Category</th><th>Amount</th><th></th></tr>`+
items.map(e=>`<tr><td>${esc(e.date)}</td><td>${esc(e.title)}</td><td>${esc(e.category)}</td><td>${fmt(e.amountCents)}</td>
<td><button class="danger" onclick="del(${e.id})">Delete</button></td></tr>`).join('')+'</table></div>':'<p>No expenses.</p>';}
window.del=async id=>{try{await api('/expenses/'+id,{method:'DELETE'});msg('Deleted');load();}catch(e){msg(e.message);}};
f.onsubmit=async e=>{e.preventDefault();try{await api('/expenses',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({title:title.value,category:category.value,amountCents:Math.round(Number(amount.value)*100),date:date.value})});const d=date.value;f.reset();date.value=d;msg('Expense added');load();}catch(err){msg(err.message);}};
filter.onsubmit=e=>{e.preventDefault();load().catch(err=>msg(err.message));};load().catch(e=>msg(e.message));</script></body></html>)HTML";
}
}  // namespace webui
