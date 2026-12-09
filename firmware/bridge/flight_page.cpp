// Project: flight log viewer page (ADR-13). Definitions of flight_page.h.

#include "flight_page.h"

#include <Arduino.h>

#include "status_page.h"

static const char kFlightPage[] = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Flight log</title><style>
:root{--bg:#fff;--ink:#191919;--dim:#666;--line:#e3e3e3;--s1:#257de0;--s2:#f47230;--s3:#00b894;--bad:#c93a3a;--amb:#966000}
@media (prefers-color-scheme:dark){:root{--bg:#191919;--ink:#efefef;--dim:#9c9c9c;--line:#383838;--s1:#338ced;--s2:#e76624;--s3:#00a888;--bad:#ec6a6a;--amb:#f0b030}}
body{margin:0 auto;background:var(--bg);color:var(--ink);font:15px/1.4 system-ui,sans-serif;padding:12px 12px 76px;max-width:760px}
h1{font-size:17px;margin:0 0 2px}h2{font-size:14px;margin:18px 0 4px}.dim{color:var(--dim);font-size:13px}
.card{border:1px solid var(--line);border-radius:8px;padding:10px;margin:10px 0}
.nums{display:flex;gap:18px;flex-wrap:wrap}.nums b{display:block;font-size:22px}
svg{width:100%;display:block;touch-action:pan-y}text{fill:var(--dim);font-size:11px}
nav{position:fixed;left:0;right:0;bottom:0;display:flex;gap:6px;padding:10px;background:var(--bg);border-top:1px solid var(--line)}
nav a{flex:1;text-align:center;padding:10px 4px;border:1px solid var(--line);border-radius:8px;color:var(--ink);text-decoration:none}
nav a.on{border-color:var(--s1);font-weight:600}
.key{display:inline-block;width:10px;height:3px;margin:0 4px 3px 10px}
table{border-collapse:collapse;width:100%;font-size:13px}td{border-top:1px solid var(--line);padding:4px 6px 4px 0;vertical-align:top}
.bad{color:var(--bad)}.amb{color:var(--amb)}button,.btn{font:inherit;padding:8px 12px;border-radius:8px;border:1px solid var(--line);background:none;color:var(--ink);margin:0 6px 6px 0;text-decoration:none;display:inline-block}
</style></head><body>
<h1>Flight log</h1><div class="dim" id="src">Loading</div><div id="main"></div><nav id="nav"></nav>
<script>
let bridge=false;const main=document.getElementById('main'),$=i=>document.getElementById(i);
const num=v=>v===''||v==null?null:+v,el=h=>{const d=document.createElement('div');d.innerHTML=h;return d.firstElementChild};
const key=r=>+r.start*1e7+ +r.uptime_s,hm=s=>{s=+s;return Math.floor(s/60)+':'+String(s%60).padStart(2,'0')};
const when=r=>r.utc?r.utc.slice(11,16)+' UTC':'start '+r.start+' +'+hm(r.uptime_s);
function parse(t){const L=t.split(/\r?\n/).filter(Boolean),h=(L.shift()??'').split(',');return L.map(l=>{const c=l.split(','),o={};h.forEach((k,i)=>o[k]=c[i]===undefined?'':c[i]);return o})}
function readLog(inputs){
  let minutes=[],events=[];
  for(const input of inputs){
    const rows=parse(input);
    if(!rows.length)continue;
    if('supply_min_v' in rows[0])minutes=rows;
    else if('event' in rows[0])events=rows;
  }
  return interpret(minutes,events);
}
function interpret(minutes,events){
  const starts=new Map();
  function getStart(id){
    if(!starts.has(id))starts.set(id,{id,rows:[],events:[]});
    return starts.get(id);
  }
  events.forEach((e,i)=>getStart(e.start).events.push({row:e,index:i}));
  minutes.forEach(r=>getStart(r.start).rows.push(r));
  const flights=[],orderedStarts=[...starts.values()].sort((a,b)=>(+a.id)-(+b.id));
  orderedStarts.forEach(s=>{
    let active=null;
    const finish=(landing,cut)=>{
      const takeoff=active,takeoffAt=+takeoff.row.uptime_s;
      const landAt=landing?+landing.row.uptime_s:Infinity;
      const next=landing?s.events.find(x=>x.index>landing.index&&x.row.event==='takeoff'):cut;
      const nextAt=next?+next.row.uptime_s:Infinity,nextIndex=next?.index??Infinity;
      const rows=s.rows.filter(r=>+r.uptime_s>=takeoffAt&&+r.uptime_s<=landAt&&(!cut||+r.uptime_s<nextAt));
      // Events have CSV order even when their uptime seconds are equal.
      const flightEvents=s.events.filter(x=>x.index>=takeoff.index&&x.index<nextIndex&&+x.row.uptime_s<=landAt+60);
      const countAfter=(landing??takeoff).index;
      const noTrack=flightEvents.find(x=>x.row.event==='no_track'&&x.index>countAfter&&+x.row.uptime_s<=landAt+5);
      const count=noTrack&&/\bcount\s+(\d+)/i.exec(noTrack.row.detail);
      flights.push({a:takeoff.row,b:landing&&landing.row,rows,ev:flightEvents.map(x=>x.row),nt:count?+count[1]:null});
      active=null;
    };
    s.events.forEach(x=>{
      if(x.row.event==='takeoff'){
        if(active)finish(null,x);
        active=x;
      }else if(x.row.event==='landing'&&active)finish(x,null);
    });
    if(active)finish(null,null);
  });
  const first=flights[0];
  let retainedPrefix=false;
  if(first){
    const before=key(first.a),rows=minutes.filter(r=>key(r)<before),eventsBefore=events.filter(e=>key(e)<before&&e.event!=='start');
    const firstStart=orderedStarts[0];
    const hasStart=events.some(e=>String(e.start)===firstStart.id&&e.event==='start');
    retainedPrefix=(rows.length+eventsBefore.length>0&&(!hasStart||eventsBefore.some(e=>e.event==='landing')||
      rows.some(r=>{const v=num(r.speed_kmh);return v!=null&&v>=30})));
  }
  return {minutes,events,flights,showWhole:!flights.length||retainedPrefix,
    whole:{rows:minutes,ev:events,nt:null}};
}
let log=readLog([]);
function chart(title,series,rows,o={}){
  const W=360,H=o.h||92,L=34,R=4,T=6,B=16,all=series.flatMap(s=>rows.map(r=>s.f(r))).filter(v=>v!=null);
  if(!all.length||rows.length<2)return el(`<section><h2>${title}</h2><div class="dim">No values</div></section>`);
  let lo=o.lo??Math.min(...all),hi=o.hi??Math.max(...all);if(hi===lo)hi=lo+1;
  const x=i=>L+(W-L-R)*i/(rows.length-1),y=v=>T+(H-T-B)*(1-(v-lo)/(hi-lo));let s='';
  for(const v of [lo,hi])s+=`<line x1="${L}" x2="${W-R}" y1="${y(v)}" y2="${y(v)}" stroke="var(--line)"/><text x="0" y="${y(v)+4}">${hi-lo<5?Math.round(v*100)/100:Math.round(v*10)/10}</text>`;
  rows.forEach((r,i)=>{if(i&&r.start!==rows[i-1].start)s+=`<line x1="${x(i)}" x2="${x(i)}" y1="${T}" y2="${H-B}" stroke="var(--bad)" stroke-dasharray="3 3"/>`});
  s+=`<text x="${L}" y="${H-3}">${when(rows[0])}</text><text x="${W-R-70}" y="${H-3}">${when(rows[rows.length-1])}</text>`;
  series.forEach((se,k)=>{let d='',pen=false;rows.forEach((r,i)=>{const v=se.f(r);if(v==null){pen=false;return}d+=(pen?'L':'M')+x(i).toFixed(1)+' '+y(v).toFixed(1);pen=true});
    s+=`<path d="${d}" fill="none" stroke="var(--s${k+1})" stroke-width="2"/>`});
  s+=`<line class="cur" y1="${T}" y2="${H-B}" stroke="var(--ink)" opacity="0"/>`;
  const leg=series.length>1?series.map((se,k)=>`<span class="key" style="background:var(--s${k+1})"></span>${se.n}`).join(''):'';
  const box=el(`<section><h2>${title} <span class="dim">${leg}</span></h2><svg viewBox="0 0 ${W} ${H}">${s}</svg><div class="dim read">&nbsp;</div></section>`);
  const svg=box.querySelector('svg'),mv=e=>{const b=svg.getBoundingClientRect(),i=Math.max(0,Math.min(rows.length-1,Math.round(((e.clientX-b.left)/b.width*W-L)/(W-L-R)*(rows.length-1))));
    const c=svg.querySelector('.cur');c.setAttribute('x1',x(i));c.setAttribute('x2',x(i));c.setAttribute('opacity','.5');
    box.querySelector('.read').textContent=when(rows[i])+'  '+series.map(se=>(series.length>1?se.n+' ':'')+(se.f(rows[i])??'–')).join(' · ')};
  svg.onpointermove=mv;svg.onpointerdown=mv;return box}
const lv=e=>{const m=/level (\d)/.exec(e.detail);return m?+m[1]:2},
 wk=e=>/advisory/.test(e.detail)?'advisory':/ zone/.test(e.detail)?'Alert Zone':/obstacle/.test(e.detail)?'obstacle':'early warning',
 wt=e=>{const l=lv(e);return `<span class="${l===1?'amb':'bad'}">Level ${l}${l===1?' '+wk(e):''}</span> ${e.detail.replace(/^level \d ?/,'')}`},
 wn=(w,k)=>w.filter(e=>lv(e)===1&&wk(e)===k).length;
const hasFlarm=rows=>rows.some(r=>['flarm_tx','flarm_gps','flarm_power','flarm_aircraft_max','nearest_m','within_1km','farthest_m'].some(k=>num(r[k])!=null));
const views={
 flights(d){const f=d.flights;
  if(!f.length)main.append(el('<div class="card"><b>No flight found</b><div class="dim">A flight starts at 30 km/h GPS ground speed and ends 30 s below 20 km/h. '+d.minutes.length+' minutes logged.</div></div>'));
  f.forEach((x,i)=>{const sp=x.rows.map(r=>num(r.speed_kmh)).filter(v=>v!=null),al=x.rows.map(r=>num(r.gps_alt_m)).filter(v=>v!=null),
    ch=[...new Set(x.ev.filter(e=>e.event==='radio'&&e.active_mhz).map(e=>e.active_mhz))],mins=x.rows.length;
    main.append(el(`<div class="card"><b>Flight ${i+1}</b> <span class="dim">${when(x.a)}${x.b?' to '+when(x.b):' · Landing not recorded'}</span>
     <div class="nums"><div><b>${Math.floor(mins/60)}:${String(mins%60).padStart(2,'0')}</b>h:min</div><div><b>${al.length?Math.max(...al):'–'}</b>max m (GPS)</div><div><b>${sp.length?Math.max(...sp):'–'}</b>max km/h ground</div></div>
     <div class="dim">Radio active: ${ch.join(', ')||'none logged'}</div></div>`))})},
 traffic(d){const sets=[...(d.showWhole?[{n:'Whole log',...d.whole}]:[]),...d.flights.map((x,i)=>({n:'Flight '+(i+1),rows:x.rows,ev:x.ev,nt:x.nt}))];
  if(!hasFlarm(d.minutes))main.append(el('<div class="card"><b>FLARM values unknown</b><div class="dim">The retained minute rows have no readable FLARM fields. Older records or unavailable FLARM output can leave these fields blank.</div></div>'));
  sets.forEach(s=>{const r=s.rows,w=s.ev.filter(e=>e.event==='warning'),w2=w.filter(e=>lv(e)!==1),near=r.map(q=>num(q.nearest_m)).filter(v=>v!=null),rx=r.map(q=>num(q.flarm_aircraft_max)).filter(v=>v!=null),
    off=r.filter(q=>num(q.flarm_tx)===0).length,txKnown=r.some(q=>num(q.flarm_tx)!=null),flarmStatus=off?`FLARM not transmitting in ${off} min`:txKnown?'FLARM transmitting':'FLARM status unknown';
   main.append(el(`<div class="card"><b>${s.n}</b><div class="nums"><div><b>${rx.length?Math.max(...rx):'–'}</b>most aircraft received</div>
    <div><b>${near.length?Math.min(...near)+' m':'–'}</b>closest</div><div><b>${w2.length}</b>FLARM warnings</div><div><b>${wn(w,'early warning')+wn(w,'obstacle')}</b>early warnings</div><div><b>${wn(w,'advisory')}</b>advisories</div><div><b>${wn(w,'Alert Zone')}</b>Alert Zone visits</div><div><b>${s.nt==null?'–':s.nt}</b>no track</div></div>
    <div class="dim">${off?'<span class="bad">'+flarmStatus+'</span>':flarmStatus}. No aircraft ID, track or replay is kept. Aircraft with "no track" are only counted.</div></div>`));
   main.append(chart('Nearest aircraft, m',[{f:q=>num(q.nearest_m)}],r,{lo:0}),chart('Within 1 km, most at a time',[{f:q=>num(q.within_1km)}],r,{lo:0,h:70}),
    chart('Farthest aircraft heard, m',[{f:q=>num(q.farthest_m)}],r,{lo:0}));
   if(w.length)main.append(el('<table>'+w.map(e=>`<tr><td>${when(e)}</td><td>${wt(e)}</td></tr>`).join('')+'</table>'))})},
 happened(d){const M=d.minutes,E=d.events,g=[],sd=M.map(r=>num(r.supply_min_v)).filter(v=>v!=null),sl=M.reduce((a,r)=>a+(+r.supply_low_s||0),0);
  const st=E.filter(e=>e.event==='start').slice(1),hot=M.map(r=>num(r.chip_c)).filter(v=>v!=null),mem=M.map(r=>num(r.free_memory_min)).filter(v=>v!=null);
  const uart=M.reduce((a,r)=>a+(+r.zander_errors||0)+(+r.flarm_errors||0)+(+r.radio_errors||0),0);
  const fe=E.filter(e=>e.event==='flarm_error');
  const add=(ok,t,d)=>g.push(`<div class="card"><b class="${ok?'':'bad'}">${ok?'✓':'⚠'} ${t}</b><div>${d}</div></div>`);
  add(!st.length,'Restarts',st.length?st.map(e=>when(e)+': '+e.detail).join('<br>'):'None after the first start in the log');
  add(!sl,'Low supply',sl?sl+' s below the threshold; lowest '+Math.min(...sd)+' V':(sd.length?'Lowest '+Math.min(...sd)+' V':'No reading'));
  add(!hot.length||Math.max(...hot)<80,'Chip temperature',hot.length?'Highest '+Math.max(...hot)+' °C':'No reading');
  add(!mem.length||Math.min(...mem)>30000,'Memory',mem.length?'Lowest free '+Math.round(Math.min(...mem)/1000)+' kB':'No reading');
  add(!uart,'Serial receive errors',uart?uart+' in the log':'None');
  add(!fe.length,'FLARM errors',fe.length?fe.map(e=>when(e)+': '+e.detail).join('<br>'):'None logged (severity 2 or 3)');
  const ph=M.filter(r=>r.phones_min==='0').length,phKnown=M.some(r=>num(r.phones_min)!=null);add(!ph,'Phones on Wi-Fi',ph?'None connected in '+ph+' min':phKnown?'Always at least one':'No reading');
  main.append(...g.map(el));main.append(el('<h2>Events</h2>'),el('<table>'+E.map(e=>`<tr><td>${when(e)}</td><td>${e.event}</td><td>${e.event==='warning'?wt(e):e.detail}${e.active_mhz?' '+e.active_mhz+(e.standby_mhz?' · standby '+e.standby_mhz:''):''}</td></tr>`).join('')+'</table>'))},
 timeline(d){const r=d.minutes;main.append(chart('Height, m (GPS)',[{f:q=>num(q.gps_alt_m)}],r),chart('Ground speed, km/h',[{f:q=>num(q.speed_kmh)}],r,{lo:0}),
  chart('Supply, lowest per minute, V',[{f:q=>num(q.supply_min_v)}],r),chart('Received per minute, kB',[{n:'Zander',f:q=>Math.round(q.zander_bytes/1000)},{n:'FLARM',f:q=>Math.round(q.flarm_bytes/1000)},{n:'Radio',f:q=>Math.round(q.radio_bytes/1000)}],r,{lo:0}),
  chart('Phones on Wi-Fi',[{f:q=>num(q.phones_min)}],r,{lo:0,h:70}),chart('Wi-Fi signal, dBm',[{f:q=>num(q.weakest_dbm)}],r),
  chart('Chip temperature, °C',[{f:q=>num(q.chip_c)}],r),chart('Free memory, lowest kB',[{f:q=>q.free_memory_min===''?null:Math.round(q.free_memory_min/1000)}],r,{lo:0}))}
};
const names={flights:'Flights',traffic:'Traffic',happened:'What happened',timeline:'Timeline'};
function bar(){const b=el('<p></p>');
  if(bridge){b.innerHTML='<a class="btn" href="/api/flightlog/minutes.csv" download>minutes.csv</a><a class="btn" href="/api/flightlog/events.csv" download>events.csv</a><a class="btn" href="/flightlog" download="flightlog-viewer.html">Save the viewer</a><button id="clr">Clear the log</button>';
    main.append(b);$('clr').onclick=()=>{if(confirm('Delete the whole flight log from the bridge? Download it first.'))fetch('/api/flightlog/clear',{method:'POST'}).then(()=>load())}}
  else{b.innerHTML='<label class="btn">Open the two CSV files <input id="pick" type="file" accept=".csv,text/csv" multiple hidden></label><div class="dim">Pick minutes.csv and events.csv from the bridge. To get this viewer without the bridge, use Save the viewer on the bridge page.</div>';
    main.append(b);$('pick').onchange=async e=>{log=readLog(await Promise.all(Array.from(e.target.files,f=>f.text())));show()}}}
function show(){const v=views[location.hash.slice(1)]?location.hash.slice(1):'flights';main.innerHTML='';
  $('src').textContent=log.minutes.length+' minutes, '+log.events.length+' events'+(bridge?' · from the bridge':'')+' · times UTC when a GPS fix was known';
  if(log.minutes.length||log.events.length)views[v](log);else main.append(el('<div class="card">The log is empty.</div>'));bar();
  $('nav').innerHTML=Object.entries(names).map(([k,n])=>`<a class="${k===v?'on':''}" href="#${k}">${n}</a>`).join('');scrollTo(0,0)}
function load(){return Promise.all(['minutes','events'].map(n=>fetch('/api/flightlog/'+n+'.csv',{cache:'no-store'}).then(r=>{if(!r.ok)throw 0;return r.text()}))).then(inputs=>{log=readLog(inputs);bridge=true;show()}).catch(()=>{log=readLog([]);bridge=false;show()})}
onhashchange=show;load();
</script></body></html>)HTML";

void flightPageRoutes() {
    statusServer.on("/flightlog", HTTP_GET, []() {
        statusServer.sendHeader("Cache-Control", "no-store");
        statusServer.send_P(200, "text/html", kFlightPage);
    });
}
