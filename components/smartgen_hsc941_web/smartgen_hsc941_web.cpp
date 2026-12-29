#include "smartgen_hsc941_web.h"
#include "esphome/core/log.h"
#include "esphome/core/application.h"
#include <esp_timer.h>
#include <cstring>
#include <ctime>
#include <sys/stat.h>
#include <driver/ledc.h>

namespace esphome {
namespace smartgen_hsc941_web {

static const char *const TAG = "smartgen_hsc941_web";

// ============================================================
//  Dashboard HTML  –  stored in flash (.rodata), NOT IRAM
// ============================================================
const char SmartgenHSC941Web::DASHBOARD_HTML[] = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#0c0e14">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<link rel="manifest" href="/manifest.json">
<title>HSC941 Genset Controller</title>
<style>
*,*::before,*::after{box-sizing:border-box;margin:0;padding:0}
:root{
 --bg:#0c0e14;--surface:#141720;--card:#1a1e2b;--border:#252a3a;
 --text:#dee2ec;--dim:#8b93b3;--faint:#3a4060;
 --red:#ef4444;--orange:#f59e0b;--green:#22c55e;--blue:#3b82f6;--cyan:#06b6d4;--purple:#a855f7;
 --red-bg:#ef444418;--orange-bg:#f59e0b18;--green-bg:#22c55e18;--blue-bg:#3b82f618;
 --gauge-track:#1e2235;--gauge-card:#1f2436;--gauge-border:#2d3350;--radius:10px;
}
html{font-size:16px}
body{font-family:'Inter',system-ui,-apple-system,sans-serif;background:var(--bg);color:var(--text);min-height:100vh;overflow-x:hidden}
@media(max-width:768px){html{font-size:15px}}

/* ── Header ── */
.hdr{background:var(--surface);border-bottom:1px solid var(--border);padding:10px 20px;display:flex;align-items:center;justify-content:space-between;position:sticky;top:0;z-index:50;backdrop-filter:blur(12px);gap:8px}
.hdr-left{display:flex;align-items:center;gap:10px;min-width:0}
.hdr-logo{width:32px;height:32px;background:linear-gradient(135deg,var(--blue),var(--cyan));border-radius:8px;display:flex;align-items:center;justify-content:center;flex-shrink:0}
.hdr-logo svg{width:18px;height:18px;fill:#fff}
.hdr-title{font-size:1rem;font-weight:700;letter-spacing:-.02em;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.hdr-sub{font-size:.65rem;color:var(--dim);font-weight:500;letter-spacing:.04em;text-transform:uppercase}
.hdr-right{display:flex;align-items:center;gap:6px;flex-shrink:0}
.hdr-sep{width:1px;height:18px;background:var(--border);margin:0 2px;flex-shrink:0}
.badge-ok{background:#16a34a;color:#fff}
.badge-unk{background:var(--card);color:var(--text);border:1px solid var(--border)}
.badge-warn{background:#d97706;color:#fff;animation:pulse-warn 1.5s infinite}
.badge-sd{background:#dc2626;color:#fff;animation:pulse-sd 1s infinite}
@keyframes pulse-warn{0%,100%{opacity:1}50%{opacity:.6}}
@keyframes pulse-sd{0%,100%{opacity:1}50%{opacity:.5}}
/* ── Nav Tabs ── */
.nav{display:flex;gap:0;background:var(--surface);border-bottom:1px solid var(--border);padding:0 16px;position:sticky;top:52px;z-index:49;align-items:center;justify-content:space-between;flex-wrap:wrap}
.nav-tabs{display:flex;gap:0}
.nav-tab{padding:10px 16px;font-size:.75rem;font-weight:600;letter-spacing:.03em;text-transform:uppercase;color:var(--dim);cursor:pointer;border-bottom:2px solid transparent;transition:color .2s,border-color .2s;user-select:none;background:none;border-top:none;border-left:none;border-right:none;white-space:nowrap}
.nav-tab:hover{color:var(--text)}
.nav-tab.active{color:var(--blue);border-bottom-color:var(--blue)}
.env-bar{display:flex;gap:12px;align-items:center;margin-left:auto;padding:4px 4px 4px 0}
.env-item{display:flex;align-items:center;gap:4px;font-size:.72rem;color:var(--dim)}
.env-val{font-weight:700;color:var(--text);font-size:.8rem}
.env-unit{font-size:.65rem;color:var(--dim)}
.section{display:none}
.section.active{display:block}
.badge{padding:3px 8px;border-radius:20px;font-size:.62rem;font-weight:700;letter-spacing:.04em;text-transform:uppercase;white-space:nowrap}
.badge-conn{background:var(--green-bg);color:var(--green);border:1px solid #22c55e30}
.badge-disc{background:var(--red-bg);color:var(--red);border:1px solid #ef444430;animation:pulse-red 2s infinite}
.badge-mode{background:var(--blue-bg);color:var(--blue);border:1px solid #3b82f630}
.badge-auto{background:var(--green-bg);color:var(--green);border:1px solid #22c55e30}
.badge-manual{background:#f59e0b18;color:var(--orange);border:1px solid #f59e0b30}
.unit-toggle{background:var(--card);border:1px solid var(--border);color:var(--dim);padding:3px 8px;border-radius:20px;font-size:.62rem;font-weight:700;letter-spacing:.04em;cursor:pointer;transition:color .2s,border-color .2s;user-select:none}
.unit-toggle:hover{color:var(--text);border-color:var(--blue)}
.badge-stop{background:var(--red-bg);color:var(--red);border:1px solid #ef444430}
@keyframes pulse-red{0%,100%{opacity:1}50%{opacity:.6}}
/* ── Mobile: Header + Nav ── */
@media(max-width:600px){
.hdr{padding:8px 12px}
.hdr-logo{width:28px;height:28px;border-radius:6px}.hdr-logo svg{width:16px;height:16px}
.hdr-title{font-size:.85rem}
.hdr-sub{display:none}
.hdr-right{gap:4px}
.hdr-sep{height:14px;margin:0 1px}
.badge{padding:2px 6px;font-size:.56rem}
.unit-toggle{padding:2px 6px;font-size:.56rem}
.nav{top:44px;padding:0 8px}
.nav-tab{padding:8px 10px;font-size:.68rem}
.env-bar{gap:8px;font-size:.65rem}
.env-item{font-size:.65rem}
.env-val{font-size:.72rem}
}
@media(max-width:380px){
.hdr-title{font-size:.78rem}
.hdr-logo{width:24px;height:24px}.hdr-logo svg{width:14px;height:14px}
.hdr-right{gap:3px}
.badge{padding:2px 5px;font-size:.52rem}
.unit-toggle{padding:2px 5px;font-size:.52rem}
.nav{top:40px}
.nav-tab{padding:7px 8px;font-size:.62rem}
.env-bar{display:none}
}

/* ── Layout ── */
.main{max-width:1400px;margin:0 auto;padding:16px 20px 80px}
@media(min-width:769px){.main{margin-left:76px;max-width:calc(1400px + 76px)}}
.row{display:grid;gap:12px;margin-bottom:12px}
.st-band{display:flex;align-items:center;gap:16px;padding:18px 20px;margin-bottom:16px;background:var(--card);border:1px solid var(--border);border-radius:var(--radius)}
.st-band.ok{background:var(--green-bg);border-color:#22c55e35}
.st-band.w{background:var(--orange-bg);border-color:#f59e0b35}
.st-band.sd{background:var(--red-bg);border-color:#ef444435}
.st-band .lamp{width:18px;height:18px;border-radius:50%;flex-shrink:0}
.st-band .lamp.off{background:none;border:2px solid var(--dim)}
.st-head{font-size:1.5rem;font-weight:700;line-height:1.2;letter-spacing:-.02em;margin:0;text-wrap:balance}
.st-sub{font-size:.85rem;line-height:1.4;margin:4px 0 0;font-variant-numeric:tabular-nums}
.st-sub:empty{display:none}
@media(max-width:600px){.st-band{gap:12px;padding:14px}.st-head{font-size:1.25rem}}
.r-gauges{grid-template-columns:repeat(4,1fr)}
.r-dual{grid-template-columns:1fr 1fr}
.r-triple{grid-template-columns:1fr 1fr 1fr}
.r-full{grid-template-columns:1fr}
@media(max-width:1024px){.r-gauges{grid-template-columns:repeat(2,1fr)}.r-triple{grid-template-columns:1fr}}
@media(max-width:600px){.r-gauges{grid-template-columns:1fr 1fr}.r-dual{grid-template-columns:1fr}}

/* ── Card ── */
.card{background:var(--card);border:1px solid var(--border);border-radius:var(--radius);overflow:hidden}
.r-gauges .card{background:var(--gauge-card);border-color:var(--gauge-border)}
.card-hd{padding:10px 14px;border-bottom:1px solid var(--border);display:flex;align-items:center;gap:8px}
.card-hd .ico{width:16px;height:16px;opacity:.5}
.card-hd h2{font-size:.72rem;font-weight:600;text-transform:uppercase;letter-spacing:.06em;color:var(--dim)}
.card-body{padding:14px}

/* ── Gauge (SVG ring) ── */
.gauge-wrap{display:flex;flex-direction:column;align-items:center;padding:16px 8px}
.gauge-svg{width:140px;height:140px}
.gauge-track{fill:none;stroke:var(--gauge-track);stroke-width:10;stroke-linecap:round}
.gauge-fill{fill:none;stroke-width:10;stroke-linecap:round;transition:stroke-dashoffset .8s cubic-bezier(.4,0,.2,1),stroke .5s}
.gauge-center{font-size:1.8rem;font-weight:700;fill:var(--text);text-anchor:middle;dominant-baseline:central}
.gauge-unit{font-size:.75rem;fill:var(--dim);text-anchor:middle;font-weight:500}
.gauge-label{margin-top:6px;font-size:.85rem;font-weight:600;color:var(--dim);text-transform:uppercase;letter-spacing:.05em}
.gauge-range{font-size:.7rem;color:var(--dim);margin-top:2px}

/* ── Data Table ── */
.dtable{width:100%;border-collapse:collapse}
.dtable tr{border-bottom:1px solid #ffffff06}
.dtable tr:last-child{border-bottom:none}
.dtable td{padding:7px 0;vertical-align:middle}
.dtable .dlbl{color:var(--dim);font-size:.75rem;font-weight:500;width:50%}
.dtable .dval{text-align:right;font-size:.85rem;font-weight:600;font-variant-numeric:tabular-nums;white-space:nowrap}
.dtable .dunit{color:var(--dim);font-size:.7rem;font-weight:400;margin-left:3px}

/* ── Phase bars (3-phase visual) ── */
.phases{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px;margin-top:10px}
.phase{background:var(--surface);border-radius:8px;padding:10px;text-align:center}
.phase-label{font-size:.65rem;font-weight:700;color:var(--dim);text-transform:uppercase;letter-spacing:.06em;margin-bottom:6px}
.phase-val{font-size:1.25rem;font-weight:700;font-variant-numeric:tabular-nums}
.phase-sub{font-size:.65rem;color:var(--dim);margin-top:3px;font-weight:500}
.ph-a .phase-val{color:#f87171}.ph-b .phase-val{color:#fbbf24}.ph-c .phase-val{color:#60a5fa}
.ph-a{border-top:2px solid #f87171}.ph-b{border-top:2px solid #fbbf24}.ph-c{border-top:2px solid #60a5fa}

/* ── Annunciator Panel ── */
.ann-summary{display:flex;flex-direction:column;gap:6px}
.ann-active-list{display:flex;flex-direction:column;gap:4px}
.ann-active{display:flex;align-items:center;gap:10px;padding:8px 12px;border-radius:6px;font-size:.78rem;font-weight:600;animation:ann-pulse 2s ease-in-out infinite}
.ann-active.sd{background:#ef444418;border:1px solid #ef444435;color:#fca5a5}
.ann-active.w{background:#f59e0b18;border:1px solid #f59e0b35;color:#fcd34d}
@keyframes ann-pulse{0%,100%{opacity:1}50%{opacity:.7}}
.ann-active .ann-icon{width:18px;height:18px;flex-shrink:0}
.ann-ok{display:flex;align-items:center;gap:10px;padding:16px;border-radius:8px;background:#22c55e08;border:1px solid #22c55e20;color:var(--green);font-size:.82rem;font-weight:600}
.ann-ok svg{width:20px;height:20px;flex-shrink:0}
.ann-unk{display:flex;align-items:flex-start;gap:10px;padding:16px;border-radius:8px;background:var(--surface);border:1px solid var(--border);color:var(--text);font-size:.82rem;font-weight:600;line-height:1.4}
.ann-unk svg{width:20px;height:20px;flex-shrink:0;margin-top:1px}
.ann-unk span{display:block;font-weight:400;margin-top:2px}
.ann-toggle{display:flex;align-items:center;gap:6px;margin-top:8px;padding:0;background:none;border:none;color:var(--dim);font-size:.65rem;cursor:pointer;letter-spacing:.04em;text-transform:uppercase;font-weight:600;transition:color .2s}
.ann-toggle:hover{color:var(--accent)}
.ann-toggle svg{width:12px;height:12px;transition:transform .2s}
.ann-toggle.open svg{transform:rotate(180deg)}
.ann-full{display:none;margin-top:8px}
.ann-full.show{display:block}
.ann-grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(175px,1fr));gap:2px}
.ann{display:flex;align-items:center;gap:8px;padding:5px 10px;border-radius:4px;font-size:.68rem;font-weight:500;color:var(--dim);transition:all .3s}
.ann.active-sd{background:#ef444415;color:#fca5a5}.ann.active-w{background:#f59e0b15;color:#fcd34d}
.ann .lamp{width:8px;height:8px;border-radius:50%;flex-shrink:0;transition:all .3s}
.lamp.off{background:#252a3a}
.lamp.red{background:var(--red);box-shadow:0 0 6px var(--red)}
.lamp.amber{background:var(--orange);box-shadow:0 0 6px var(--orange)}
.lamp.green{background:var(--green);box-shadow:0 0 6px var(--green)}
.lamp.blue{background:var(--blue);box-shadow:0 0 4px var(--blue)}

/* ── I/O row ── */
.io-grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(180px,1fr));gap:6px}
.io-subhd{grid-column:1/-1;font-size:.62rem;font-weight:700;text-transform:uppercase;letter-spacing:.08em;color:var(--dim);padding:6px 0 2px;border-bottom:1px solid var(--border);margin-top:4px}
.io-subhd:first-child{margin-top:0}
.io-item{display:flex;align-items:center;gap:8px;padding:8px 12px;border-radius:8px;font-size:.74rem;font-weight:500;color:var(--dim);background:var(--surface);border:1px solid transparent;transition:all .3s}
.io-item .io-lbl{flex:1}
.io-item .io-state{font-size:.6rem;font-weight:700;letter-spacing:.06em;text-transform:uppercase;padding:2px 8px;border-radius:4px;flex-shrink:0}
.io-item.off-state .io-state{background:#ffffff08;color:var(--dim)}
.io-item.on-green{color:var(--text);background:#22c55e0d;border-color:#22c55e25}
.io-item.on-green .io-state{background:#22c55e28;color:var(--green)}
.io-item.on-blue{color:var(--text);background:#3b82f60d;border-color:#3b82f625}
.io-item.on-blue .io-state{background:#3b82f628;color:var(--blue)}
.io-item.on-red{color:var(--text);background:#ef44440d;border-color:#ef444425}
.io-item.on-red .io-state{background:#ef444428;color:var(--red)}
.io-item.on-amber{color:var(--text);background:#f59e0b0d;border-color:#f59e0b25}
.io-item.on-amber .io-state{background:#f59e0b28;color:var(--orange)}
.ign-grid{display:grid;grid-template-columns:1fr 1fr;gap:8px 20px;align-items:start}
.ign-grid .io-grid{grid-template-columns:repeat(auto-fill,minmax(150px,1fr))}
.ign-diag{grid-column:1/-1;color:var(--dim);font-size:.7rem;line-height:1.5;font-variant-numeric:tabular-nums;padding-top:8px;border-top:1px solid var(--border)}
.card-hd .badge{margin-left:auto}
@media(max-width:600px){.ign-grid{grid-template-columns:1fr}}

/* ── Controls (shared button styles) ── */
.ctrl-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(130px,1fr));gap:8px}
.ctrl-btn{position:relative;border:none;border-radius:8px;padding:14px 10px;font-size:.78rem;font-weight:700;cursor:pointer;transition:all .15s;text-transform:uppercase;letter-spacing:.04em;color:#fff;overflow:hidden}
.ctrl-btn::before{content:'';position:absolute;inset:0;opacity:0;transition:opacity .15s;background:rgba(255,255,255,.08)}
.ctrl-btn:hover::before{opacity:1}
.ctrl-btn:active{transform:scale(.97)}
.ctrl-btn:disabled{opacity:.35;cursor:not-allowed;transform:none}
.btn-start{background:linear-gradient(135deg,#16a34a,#22c55e)}.btn-stop{background:linear-gradient(135deg,#dc2626,#ef4444)}
.btn-auto{background:linear-gradient(135deg,#2563eb,#3b82f6)}.btn-manual{background:linear-gradient(135deg,#d97706,#f59e0b);color:#000}
.btn-gen-on{background:linear-gradient(135deg,#0d9488,#14b8a6)}.btn-gen-off{background:linear-gradient(135deg,#9f1239,#e11d48)}
.btn-reset{background:linear-gradient(135deg,#7c3aed,#a855f7)}

/* ── Sidebar (desktop) ── */
.sidebar{position:fixed;left:0;top:92px;bottom:0;width:76px;background:var(--surface);border-right:1px solid var(--border);display:flex;flex-direction:column;align-items:center;padding:10px 0 16px;gap:4px;z-index:48;overflow-y:auto;overflow-x:hidden}
.sb-btn{position:relative;width:60px;height:auto;border:none;border-radius:10px;cursor:pointer;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:3px;padding:8px 4px 6px;transition:all .15s;color:var(--dim);background:var(--card);border:1px solid var(--border);flex-shrink:0}
.sb-btn::before{content:'';position:absolute;inset:0;border-radius:10px;opacity:0;transition:opacity .15s;background:rgba(255,255,255,.06)}
.sb-btn:hover::before{opacity:1}
.sb-btn:hover{color:var(--text);border-color:var(--faint)}
.sb-btn.active{border-color:var(--cyan);color:var(--cyan);box-shadow:0 0 6px rgba(34,211,238,.25)}
.sb-btn:active{transform:scale(.92)}
.sb-btn:disabled,.fab-item-btn:disabled,.ex-btn:disabled{opacity:.35;cursor:not-allowed;transform:none;box-shadow:none}
.sb-btn:disabled::before{display:none}
.sb-btn:disabled:hover{color:var(--dim);border-color:var(--border)}
.sb-btn.busy,.fab-item-btn.busy{opacity:1;border-color:var(--blue);color:var(--blue);animation:ctl-busy 1.2s ease-in-out infinite}
@keyframes ctl-busy{0%,100%{opacity:1}50%{opacity:.55}}
.ctl-note{font-size:.75rem;line-height:1.3;color:var(--text);text-align:center;padding:8px 6px 0;margin:0}
.fab-menu .ctl-note{background:var(--card);border:1px solid var(--border);border-radius:8px;padding:8px 12px;max-width:220px}
@media(prefers-reduced-motion:reduce){.sb-btn.busy,.fab-item-btn.busy{animation:none}}
.sb-btn svg{width:18px;height:18px;pointer-events:none;flex-shrink:0}
.sb-btn .sb-lbl{font-size:.56rem;font-weight:700;text-transform:uppercase;letter-spacing:.03em;line-height:1;pointer-events:none;white-space:nowrap}
.sb-divider{width:32px;height:1px;background:var(--border);margin:2px 0;flex-shrink:0}
@media(max-width:768px){.sidebar{display:none}}

/* ── FAB (mobile) ── */
.fab-wrap{display:none;position:fixed;right:16px;bottom:20px;z-index:200;flex-direction:column-reverse;align-items:center;gap:0}
.fab-toggle{width:52px;height:52px;border-radius:50%;border:none;cursor:pointer;display:flex;align-items:center;justify-content:center;background:linear-gradient(135deg,var(--blue),var(--cyan));color:#fff;box-shadow:0 4px 20px rgba(0,0,0,.4);transition:transform .2s;z-index:201}
.fab-toggle:hover{transform:scale(1.05)}
.fab-toggle.open{transform:rotate(45deg)}
.fab-toggle svg{width:24px;height:24px;pointer-events:none}
.fab-menu{display:flex;flex-direction:column-reverse;align-items:center;gap:8px;padding-bottom:12px;opacity:0;pointer-events:none;transform:translateY(10px);transition:opacity .2s,transform .2s}
.fab-menu{visibility:hidden}
.fab-wrap.open .fab-menu{opacity:1;visibility:visible;pointer-events:auto;transform:translateY(0)}
.fab-item{display:flex;align-items:center;gap:8px}
.fab-item-btn{width:42px;height:42px;border:none;border-radius:50%;cursor:pointer;display:flex;align-items:center;justify-content:center;color:#fff;box-shadow:0 2px 10px rgba(0,0,0,.35);transition:transform .12s}
.fab-item-btn:active{transform:scale(.9)}
.fab-item-btn svg{width:18px;height:18px;pointer-events:none}
.fab-label{background:#1e2235;color:var(--text);font-size:.65rem;font-weight:600;padding:3px 8px;border-radius:5px;white-space:nowrap;border:1px solid var(--border)}
@media(max-width:768px){.fab-wrap{display:flex}}
.ctrl-btn .btn-ico{font-size:1.2rem;display:block;margin-bottom:4px}

/* ── Confirmation modal ── */
.modal-overlay{position:fixed;inset:0;background:rgba(0,0,0,.65);backdrop-filter:blur(4px);display:none;z-index:100;align-items:center;justify-content:center}
.modal-overlay.show{display:flex}
.modal{background:var(--card);border:1px solid var(--border);border-radius:12px;padding:24px;max-width:360px;width:90%;text-align:center}
.modal h3{font-size:1rem;margin-bottom:6px}.modal p{font-size:.8rem;color:var(--dim);margin-bottom:16px}
.modal-btns{display:flex;gap:8px;justify-content:center}
.modal-pin{margin:-4px 0 16px;display:flex;gap:10px;align-items:center;justify-content:center;font-size:.78rem;font-weight:600}
.modal-pin[hidden]{display:none}
.modal-pin input{width:120px;background:var(--surface);border:1px solid var(--border);border-radius:6px;color:var(--text);font:inherit;font-size:1rem;letter-spacing:.2em;text-align:center;padding:7px 8px;outline:none}
.modal-pin input:focus{border-color:var(--blue)}
.modal-btns button{padding:8px 24px;border-radius:6px;font-size:.78rem;font-weight:600;cursor:pointer;border:none;transition:all .15s}
.modal-btns .m-cancel{background:var(--surface);color:var(--text);border:1px solid var(--border)}
.modal-btns .m-confirm{background:var(--blue);color:#fff}
.modal-btns .m-danger{background:var(--red);color:#fff}

/* ── Toast ── */
.toast{position:fixed;bottom:20px;left:50%;transform:translateX(-50%) translateY(80px);background:var(--card);border:1px solid var(--border);color:var(--text);padding:10px 20px;border-radius:8px;font-size:.78rem;font-weight:600;z-index:200;transition:transform .3s cubic-bezier(.4,0,.2,1);pointer-events:none}
.toast.show{transform:translateX(-50%) translateY(0)}
.toast{max-width:calc(100vw - 32px);text-align:center}
.toast.ok{border-color:#22c55e}.toast.err{border-color:#ef4444}.toast.wait{border-color:var(--blue)}

/* ── Runtime bar ── */
.runtime-row{display:flex;gap:16px;flex-wrap:wrap}
.runtime-item{flex:1;min-width:100px;text-align:center;padding:10px;background:var(--surface);border-radius:8px}
.runtime-val{font-size:1.3rem;font-weight:700;font-variant-numeric:tabular-nums}
.runtime-lbl{font-size:.6rem;color:var(--dim);text-transform:uppercase;letter-spacing:.06em;margin-top:2px;font-weight:600}

/* ── Event log ── */
.evtlog-wrap{max-height:420px;overflow-y:auto;border:1px solid var(--border);border-radius:6px}
.evtlog-tbl{width:100%;border-collapse:collapse;font-size:.72rem}
.evtlog-tbl th{position:sticky;top:0;background:var(--surface);text-align:left;padding:6px 10px;font-size:.62rem;text-transform:uppercase;letter-spacing:.06em;color:var(--dim);border-bottom:1px solid var(--border);font-weight:600}
.evtlog-tbl td{padding:5px 10px;border-bottom:1px solid var(--border);vertical-align:top}
.evtlog-tbl tr:last-child td{border-bottom:none}
.evtlog-tbl .evt-ts{white-space:nowrap;color:var(--dim);width:145px;font-variant-numeric:tabular-nums}
.evtlog-tbl .evt-msg{color:var(--text)}
.evtlog-empty{text-align:center;padding:30px;color:var(--dim);font-size:.8rem}
.evtlog-bar{display:flex;justify-content:space-between;align-items:center;margin-bottom:10px}
.evtlog-count{font-size:.7rem;color:var(--dim)}
.evtlog-clear{font-size:.65rem;padding:4px 12px;background:transparent;border:1px solid var(--border);color:var(--dim);border-radius:4px;cursor:pointer;transition:all .2s}
.evtlog-clear:hover{border-color:var(--accent);color:var(--accent)}

/* ── Sparkline ── */
.sparkline{width:100%;height:32px;display:block;margin-top:4px}
.spark-line{fill:none;stroke-width:1.5;stroke-linecap:round;stroke-linejoin:round}
.spark-area{opacity:.15}

/* ── Battery trend ── */
.batt-card-body{padding:12px 14px}
.batt-hdr{display:flex;justify-content:space-between;align-items:center;margin-bottom:6px}
.batt-stats{display:flex;gap:14px}
.batt-stat{text-align:center}
.batt-stat-val{font-size:.95rem;font-weight:700;font-variant-numeric:tabular-nums}
.batt-stat-lbl{font-size:.52rem;color:var(--dim);text-transform:uppercase;letter-spacing:.05em;font-weight:600}
.batt-now{font-size:1.4rem;font-weight:700;font-variant-numeric:tabular-nums}
.batt-now-lbl{font-size:.52rem;color:var(--dim);text-transform:uppercase;letter-spacing:.05em;font-weight:600}
.batt-spark-wrap{width:100%;height:48px;position:relative}
.batt-spark-wrap svg{display:block;width:100%;height:100%}
@media(max-width:600px){.batt-stats{gap:10px}.batt-stat-val{font-size:.82rem}.batt-now{font-size:1.1rem}.batt-spark-wrap{height:40px}}


/* ── Maintenance ── */
.maint-item{display:flex;justify-content:space-between;align-items:center;padding:10px 12px;background:var(--surface);border-radius:8px;margin-bottom:6px;border:1px solid var(--border)}
.maint-item.maint-due{border-color:var(--orange);background:#f59e0b08}
.maint-item.maint-overdue{border-color:var(--red);background:#ef444408}
.maint-name{font-weight:600;font-size:.82rem}
.maint-info{font-size:.72rem;color:var(--dim)}
.maint-remaining{font-weight:700;font-size:.82rem}
.maint-remaining.due{color:var(--orange)}
.maint-remaining.overdue{color:var(--red)}
.maint-remaining.ok{color:var(--green)}
.maint-fields{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px;margin-top:8px}
@media(max-width:600px){.maint-fields{grid-template-columns:1fr}}
.maint-btns{display:flex;gap:8px;margin-top:10px;justify-content:flex-end}
.maint-edit-row{display:flex;align-items:center;gap:4px;margin-top:2px}
.maint-edit-row input{width:60px;padding:2px 4px;background:var(--bg);color:var(--text);border:1px solid var(--border);border-radius:4px;font-size:.72rem;text-align:center}
.maint-edit-btn{background:none;border:none;color:var(--dim);cursor:pointer;padding:1px 4px;font-size:.72rem}
.maint-edit-btn:hover{color:var(--cyan)}
.maint-toolbar{display:flex;gap:8px;margin-bottom:10px;justify-content:flex-end}
.maint-toolbar button{font-size:.68rem;padding:4px 10px;border-radius:4px;border:1px solid var(--border);background:var(--surface);color:var(--text);cursor:pointer}
.maint-toolbar button:hover{border-color:var(--cyan);color:var(--cyan)}
.maint-toolbar input[type=file]{display:none}

/* ── Fuel Estimator ── */
.fuel-bar-outer{height:20px;background:var(--surface);border-radius:10px;overflow:hidden;border:1px solid var(--border);position:relative}
.fuel-bar-inner{height:100%;border-radius:10px;transition:width .5s}
.fuel-bar-text{position:absolute;inset:0;display:flex;align-items:center;justify-content:center;font-size:.7rem;font-weight:700}
.fuel-stats{display:flex;gap:16px;margin-top:8px;flex-wrap:wrap}
.fuel-stat{font-size:.72rem;color:var(--dim)}
.fuel-stat span{font-weight:700;color:var(--text)}

/* ── Scrollbar ── */
::-webkit-scrollbar{width:6px}::-webkit-scrollbar-track{background:var(--bg)}::-webkit-scrollbar-thumb{background:var(--faint);border-radius:3px}

/* ── Relay toggle switch ── */
.relay-item{display:flex;align-items:center;gap:10px;padding:10px 14px;border-radius:8px;background:var(--surface);border:1px solid transparent;transition:all .3s}
.relay-item.relay-on{background:#22c55e0d;border-color:#22c55e25}
.relay-item .relay-lbl{flex:1;font-size:.74rem;font-weight:500;color:var(--dim)}
.relay-item.relay-on .relay-lbl{color:var(--text)}
.toggle{position:relative;width:40px;height:22px;flex-shrink:0;cursor:pointer}
.toggle input{opacity:0;width:0;height:0}
.toggle .slider{position:absolute;inset:0;background:var(--faint);border-radius:11px;transition:all .2s}
.toggle .slider::before{content:'';position:absolute;width:16px;height:16px;left:3px;bottom:3px;background:#fff;border-radius:50%;transition:all .2s}
.toggle input:checked+.slider{background:var(--green)}
.toggle input:checked+.slider::before{transform:translateX(18px)}
.relay-state{font-size:.6rem;font-weight:700;letter-spacing:.06em;text-transform:uppercase;padding:2px 8px;border-radius:4px;flex-shrink:0;min-width:28px;text-align:center}
.relay-item .relay-state{background:#ffffff08;color:var(--dim)}
.relay-item.relay-on .relay-state{background:#22c55e28;color:var(--green)}

/* ── Exercise Schedule ── */
.ex-form{display:grid;grid-template-columns:1fr 1fr;gap:10px}
@media(max-width:600px){.ex-form{grid-template-columns:1fr}}
.ex-field{display:flex;flex-direction:column;gap:4px}
.ex-field label{font-size:.68rem;font-weight:600;text-transform:uppercase;letter-spacing:.05em;color:var(--dim)}
.ex-field select,.ex-field input[type=number]{background:var(--surface);border:1px solid var(--border);border-radius:6px;color:var(--text);padding:8px 10px;font-size:.82rem;font-family:inherit;outline:none;transition:border .2s}
.ex-field select:focus,.ex-field input[type=number]:focus{border-color:var(--blue)}
.ex-field select option{background:var(--card);color:var(--text)}
.ex-row{display:flex;align-items:center;gap:12px;grid-column:1/-1}
.ex-toggle{display:flex;align-items:center;gap:10px}
.ex-toggle span{font-size:.82rem;font-weight:600}
.ex-btns{display:flex;gap:8px;grid-column:1/-1;margin-top:4px}
.chg-status{font-size:.82rem;font-weight:600;margin-bottom:6px}
.chg-status span{display:block;color:var(--dim);font-size:.72rem;font-weight:500;margin-top:2px}
.chg-sub{color:var(--dim);font-size:.7rem;font-weight:500;margin-left:6px}
.chg-ctl{display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:12px;margin-top:12px;padding-top:12px;border-top:1px solid var(--border)}
.chg-limit{display:flex;align-items:center;gap:8px;flex-wrap:wrap;font-size:.75rem;color:var(--dim);font-weight:500}
.chg-val{min-width:64px;text-align:center;color:var(--text);font-size:1.05rem;font-weight:700;font-variant-numeric:tabular-nums}
.chg-step{width:44px;height:44px;border-radius:8px;border:1px solid var(--border);background:var(--surface);color:var(--text);font-size:1.3rem;font-weight:700;line-height:1;cursor:pointer}
.chg-step:hover:not(:disabled){border-color:var(--blue)}
.chg-step:disabled,.chg-hold:disabled{opacity:.4;cursor:not-allowed}
.chg-hold{background:var(--surface);color:var(--text);border:1px solid var(--border);min-height:44px}
.chg-hold.on{background:var(--blue);color:#fff;border-color:var(--blue)}
.ex-btn{padding:10px 20px;border-radius:6px;font-size:.78rem;font-weight:700;cursor:pointer;border:none;transition:all .15s;text-transform:uppercase;letter-spacing:.04em}
.ex-btn:hover{filter:brightness(1.1)}
.ex-btn-save{background:var(--blue);color:#fff}
.ex-btn-run{background:var(--green);color:#fff}
.ex-btn-stop{background:var(--red);color:#fff}
.ex-status{grid-column:1/-1;padding:10px;background:var(--surface);border-radius:8px;font-size:.78rem}
.ex-status .ex-st-label{color:var(--dim);font-size:.68rem;font-weight:600;text-transform:uppercase;letter-spacing:.05em}
.ex-status .ex-st-value{font-weight:700;margin-left:6px}

/* ── Relay Thermostat ── */
.th-relay{background:var(--surface);border-radius:8px;padding:12px;margin-bottom:10px;border:1px solid var(--border)}
.th-relay.th-active{border-color:var(--blue)}
.th-hdr{display:flex;align-items:center;justify-content:space-between;margin-bottom:8px}
.th-name{font-weight:700;font-size:.85rem;display:flex;align-items:center;gap:10px}
.th-reading{font-size:.78rem;padding:3px 8px;border-radius:4px;background:var(--card)}
.th-reading.th-on{color:var(--green);font-weight:700}
.th-reading.th-off{color:var(--dim)}
.th-fields{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px;align-items:end}
@media(max-width:600px){.th-fields{grid-template-columns:1fr}}
.th-field{display:flex;flex-direction:column;gap:3px}
.th-field label{font-size:.65rem;font-weight:600;text-transform:uppercase;letter-spacing:.05em;color:var(--dim)}
.th-field select,.th-field input[type=number]{background:var(--card);border:1px solid var(--border);border-radius:6px;color:var(--text);padding:7px 9px;font-size:.8rem;font-family:inherit;outline:none;transition:border .2s}
.th-field select:focus,.th-field input[type=number]:focus{border-color:var(--blue)}
.th-field select option{background:var(--card);color:var(--text)}
/* ── Light Theme ── */
[data-theme="light"]{--bg:#f0f2f5;--surface:#f8f9fb;--card:#fff;--border:#d0d5dd;--text:#111827;--dim:#4b5563;--faint:#9ca3af;--gauge-track:#c0c7d0;--gauge-card:#edf0f4;--gauge-border:#d0d5dd;--red-bg:#fef2f2;--orange-bg:#fffbeb;--green-bg:#f0fdf4;--blue-bg:#eff6ff}
[data-theme="light"] .hdr,[data-theme="light"] .nav{background:#fff;border-color:#d0d5dd}
[data-theme="light"] .card{box-shadow:0 1px 3px rgba(0,0,0,.1)}
[data-theme="light"] .ex-field select,[data-theme="light"] .ex-field input,[data-theme="light"] .th-field select,[data-theme="light"] .th-field input{background:#f3f4f6}
[data-theme="light"] .relay-item{background:#f8f9fb}
[data-theme="light"] ::-webkit-scrollbar-thumb{background:#c0c4cc}
/* ── Header Icon Buttons ── */
.hdr-btn{background:var(--card);border:1px solid var(--border);border-radius:20px;color:var(--dim);cursor:pointer;font-size:.62rem;font-weight:700;letter-spacing:.04em;padding:3px 8px;line-height:1;transition:all .15s;display:inline-flex;align-items:center;justify-content:center;gap:3px;white-space:nowrap}.hdr-btn:hover{color:var(--text);border-color:var(--text)}
.hdr-btn svg{width:.62rem;height:.62rem;display:block}
@media(max-width:600px){.hdr-btn{padding:2px 6px;font-size:.56rem}.hdr-btn svg{width:.56rem;height:.56rem}}
@media(max-width:380px){.hdr-btn{padding:2px 5px;font-size:.52rem}.hdr-btn svg{width:.52rem;height:.52rem}}
/* ── PIN Lock Overlay ── */
.pin-ov{position:fixed;inset:0;background:rgba(0,0,0,.7);z-index:200;display:flex;align-items:center;justify-content:center;opacity:0;visibility:hidden;pointer-events:none;transition:opacity .2s,visibility 0s .2s}.pin-ov.show{opacity:1;visibility:visible;pointer-events:auto;transition:opacity .2s}
.pin-box{background:var(--card);border:1px solid var(--border);border-radius:14px;padding:24px 20px;width:280px;text-align:center}
.pin-box h3{margin:0 0 4px;font-size:.95rem}.pin-sub{font-size:.7rem;color:var(--dim);margin-bottom:14px}
.pin-dg{display:flex;gap:8px;justify-content:center;margin-bottom:14px}
.pin-dg input{width:42px;height:50px;background:var(--surface);border:2px solid var(--border);border-radius:8px;color:var(--text);font-size:1.3rem;text-align:center;font-weight:700;outline:none;-webkit-text-security:disc}
.pin-dg input:focus{border-color:var(--blue)}
.pin-btns{display:flex;gap:8px;justify-content:center}.pin-btns button{flex:1;padding:8px 0;border-radius:6px;font-size:.76rem;font-weight:700;cursor:pointer;border:none;transition:all .15s}
.pin-ok{background:var(--blue);color:#fff}.pin-cn{background:var(--faint);color:var(--text)}
.pin-msg{font-size:.7rem;color:var(--red);margin-top:8px;min-height:16px}

/* ── Controller Config Viewer ── */
.cfg-hint{font-size:.75rem;color:var(--dim);margin:0 0 12px;line-height:1.45}
.cfg-status{font-size:.68rem;font-weight:600;letter-spacing:.03em}
.cfg-status.loading{color:var(--orange)}
.cfg-status.ok{color:var(--green)}
.cfg-status.err{color:var(--red)}
.cfg-grp{margin-bottom:12px}
.cfg-hd-act{float:right;margin-top:-3px}
.cfg-note{font-size:.66rem;color:var(--dim);padding:5px 0 3px}
.cfg-grp-hd{font-size:.72rem;font-weight:700;text-transform:uppercase;letter-spacing:.06em;color:var(--accent);padding:6px 0 4px;border-bottom:1px solid var(--border);margin-bottom:2px}
.cfg-tbl{width:100%;border-collapse:collapse;font-size:.73rem}
.cfg-tbl td{padding:4px 8px;border-bottom:1px solid var(--border);vertical-align:middle}
.cfg-tbl tr:last-child td{border-bottom:none}
.cfg-tbl .cfg-name{color:var(--text);min-width:160px}
.cfg-tbl .cfg-val{font-weight:700;font-variant-numeric:tabular-nums;text-align:right;white-space:nowrap}
.cfg-tbl .cfg-unit{color:var(--dim);padding-left:2px;font-weight:400;font-size:.65rem}
.cfg-tbl .cfg-reg{color:var(--dim);font-size:.6rem;text-align:right;font-variant-numeric:tabular-nums;width:50px}
.cfg-raw-toggle{font-size:.68rem;color:var(--dim);cursor:pointer;padding:8px 0 2px;display:inline-block;border:none;background:none;text-decoration:underline}
.cfg-raw-toggle:hover{color:var(--accent)}
.cfg-raw{display:none;margin-top:6px}
.cfg-raw.show{display:block}
.cfg-raw-tbl{width:100%;border-collapse:collapse;font-size:.62rem;font-family:monospace}
.cfg-raw-tbl td{padding:2px 6px;border-bottom:1px solid var(--border)}
.cfg-raw-tbl .rr-addr{color:var(--dim);width:55px}
.cfg-raw-tbl .rr-hex{color:var(--cyan);width:50px;text-align:right}
.cfg-raw-tbl .rr-dec{text-align:right;width:50px}
.cfg-lbl{color:var(--dim);font-size:.62rem;font-weight:400;margin-left:4px}
.cfg-tbl .cfg-act{text-align:right;white-space:nowrap;width:132px;padding:2px 0 2px 8px}
.cfg-btn{background:none;border:1px solid var(--border);border-radius:5px;color:var(--text);font:inherit;font-size:.66rem;font-weight:600;padding:3px 10px;min-height:24px;cursor:pointer;margin-left:4px}
.cfg-btn:hover,.cfg-btn:focus-visible{border-color:var(--blue)}
.cfg-btn.pri{background:var(--blue);border-color:var(--blue);color:#fff}
.cfg-btn:disabled{opacity:.4;cursor:not-allowed}
.cfg-in{background:var(--surface);border:1px solid var(--blue);border-radius:5px;color:var(--text);font:inherit;font-weight:700;font-variant-numeric:tabular-nums;text-align:right;width:84px;padding:5px 7px;outline:none}
.cfg-sel{width:auto;max-width:230px;text-align:left;font-weight:600}
.cfg-warn{color:var(--orange);font-size:.7rem;margin-left:4px;cursor:help}
.cfg-locked{color:var(--dim);font-size:.62rem;padding-right:10px}
.cfg-rng{display:block;color:var(--dim);font-size:.6rem;font-weight:400;margin-top:2px}
.cfg-tbl tr.editing td{background:var(--surface)}

[data-theme="light"] .ann-active.sd{color:#b91c1c}
[data-theme="light"] .ann-active.w{color:#92400e}
/* Browser surfaces and input modes */
:focus-visible{outline:2px solid var(--blue);outline-offset:2px}
::selection{background:var(--blue);color:#fff}
html{scrollbar-color:var(--faint) var(--bg)}
@media(prefers-reduced-motion:reduce){*,*::before,*::after{animation:none!important;transition:none!important}}
/* Phone: the header row belongs to the status badges. The product name gives
   way (the logo stays), the offline reason and mode live in the status band,
   and every control gets a full-height touch area. */
@media(max-width:600px){
.hdr{min-height:44px}
.hdr-left>div:not(.hdr-logo){display:none}
.hdr-right{gap:6px;flex:1;min-width:0;justify-content:flex-end}
.hdr-sep{margin:0 2px}
.badge,.unit-toggle,.hdr-btn{font-size:.66rem;padding:3px 7px}
.hdr-btn svg{width:.66rem;height:.66rem}
.badge-why,#modeBadge{display:none!important}
.hdr-btn,.unit-toggle{position:relative}
.hdr-btn::after,.unit-toggle::after{content:'';position:absolute;inset:-12px -3px}
.nav{padding:0;top:44px}
.nav-tabs{flex:1 0 100%;min-width:0;overflow-x:auto;scrollbar-width:none}
.nav-tabs::-webkit-scrollbar{display:none}
.nav-tab{flex:1 0 auto;padding:15px 6px;font-size:.68rem;letter-spacing:0}
.env-bar{width:100%;margin:0;padding:4px 12px;justify-content:flex-end}
}
@media(max-width:380px){
.hdr{padding:8px}
.hdr-sep{display:none}
.hdr-right{gap:4px}
.badge,.unit-toggle,.hdr-btn{font-size:.62rem;padding:3px 6px}
.nav-tab{padding:15px 4px;font-size:.64rem}
}
</style>
</head>
<body>

<!-- Header -->
<header class="hdr">
 <div class="hdr-left">
  <div class="hdr-logo"><svg viewBox="0 0 24 24"><path d="M13 2L3 14h9l-1 8 10-12h-9l1-8z"/></svg></div>
  <div>
   <div class="hdr-title">HSC941 Genset Controller</div>
   <div class="hdr-sub" id="hdrTime">SmartGen &bull; Modbus RTU</div>
  </div>
 </div>
 <div class="hdr-right">
  <button class="hdr-btn" id="themeBtn" onclick="toggleTheme()" title="Toggle theme">&#9790;</button>
  <button class="hdr-btn" id="lockBtn" onclick="openPinModal()" title="PIN lock"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><rect x="3" y="11" width="18" height="11" rx="2"/><path d="M7 11V7a5 5 0 0110 0v4"/></svg></button>
  <button class="unit-toggle" id="unitToggle" onclick="toggleUnit()">&deg;C</button>
  <button class="unit-toggle" id="pressToggle" onclick="togglePress()">kPa</button>
  <div class="hdr-sep"></div>
  <span class="badge badge-unk" id="alarmBadge">Unknown</span>
  <span class="badge badge-disc" id="connBadge">OFFLINE</span>
  <span class="badge badge-mode" id="modeBadge">---</span>
 </div>
</header>

<nav class="nav">
 <div class="nav-tabs">
  <button class="nav-tab active" data-sec="monitor" onclick="switchSec('monitor')">Monitoring</button>
  <button class="nav-tab" data-sec="config" onclick="switchSec('config')">Configuration</button>
  <button class="nav-tab" data-sec="controller" onclick="switchSec('controller')">Controller</button>
  <button class="nav-tab" data-sec="history" onclick="switchSec('history')">History</button>
 </div>
 <div class="env-bar" id="envBar">
  <div class="env-item" id="ambItem" style="display:none"><span id="lblAmb">Ambient Temp</span>&nbsp;<span class="env-val" id="v_amb">--</span><span class="env-unit tunit">&#176;C</span></div>
  <div class="env-item" id="humItem" style="display:none"><span id="lblHum">Humidity</span>&nbsp;<span class="env-val" id="v_hum">--</span><span class="env-unit">%</span></div>
  <div class="env-item" id="mainsItem" style="display:none"><span>Mains</span>&nbsp;<span class="env-val" id="v_mains" style="color:var(--green)">OK</span></div>
 </div>
</nav>

<!-- Sidebar Controls (desktop) -->
<aside class="sidebar" id="sidebar" aria-label="Generator controls">
 <button class="sb-btn" id="sbStart" onclick="cmd(0)">
  <svg viewBox="0 0 24 24" fill="currentColor"><polygon points="6,3 20,12 6,21"/></svg><span class="sb-lbl">Start</span>
 </button>
 <button class="sb-btn" id="sbStop" onclick="cmd(1)">
  <svg viewBox="0 0 24 24" fill="currentColor"><rect x="5" y="5" width="14" height="14" rx="2"/></svg><span class="sb-lbl">Stop</span>
 </button>
 <div class="sb-divider"></div>
 <button class="sb-btn" id="sbAuto" onclick="cmd(3)">
  <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5"><path d="M23 4v6h-6"/><path d="M1 20v-6h6"/><path d="M3.51 9a9 9 0 0114.85-3.36L23 10M1 14l4.64 4.36A9 9 0 0020.49 15"/></svg><span class="sb-lbl">Auto</span>
 </button>
 <button class="sb-btn" id="sbManual" onclick="cmd(4)">
  <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M18 11V6a2 2 0 00-4 0"/><path d="M14 10V4a2 2 0 00-4 0v6"/><path d="M10 9.5V5a2 2 0 00-4 0v9"/><path d="M18 11a2 2 0 014 0v3a8 8 0 01-8 8h-2c-2.5 0-3.8-.5-5.5-2L4 16.5a2 2 0 013-2.5L8 15"/></svg><span class="sb-lbl">Manual</span>
 </button>
 <div class="sb-divider"></div>
 <button class="sb-btn" id="sbXferOn" onclick="cmd(6)">
  <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round"><path d="M18.36 6.64A9 9 0 0120.77 15"/><path d="M5.64 6.64A9 9 0 003.23 15"/><circle cx="12" cy="20" r="1"/><path d="M12 2v10"/></svg><span class="sb-lbl">Xfer On</span>
 </button>
 <button class="sb-btn" id="sbXferOff" onclick="cmd(5)">
  <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round"><path d="M18.36 6.64A9 9 0 0120.77 15"/><path d="M5.64 6.64A9 9 0 003.23 15"/><circle cx="12" cy="20" r="1"/><line x1="12" y1="2" x2="12" y2="4"/><line x1="4" y1="6" x2="18" y2="16"/></svg><span class="sb-lbl">Xfer Off</span>
 </button>
 <div class="sb-divider"></div>
 <button class="sb-btn" id="sbReset" onclick="cmd(7)">
  <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5"><polyline points="1 4 1 10 7 10"/><path d="M3.51 15a9 9 0 102.13-9.36L1 10"/></svg><span class="sb-lbl">Reset</span>
 </button>
<p class="ctl-note" id="sbNote" hidden>Controls are off until the controller is back</p>
</aside>

<main class="main">

<div class="section active" id="sec-monitor">
<!-- The one-glance answer: is it running and healthy? -->
<div class="st-band" id="stBand">
 <span class="lamp off" id="stLamp"></span>
 <div><h1 class="st-head" id="stHead" role="status">Connecting</h1><p class="st-sub" id="stSub"></p></div>
</div>
<!-- Gauges Row -->
<div class="row r-gauges">
 <div class="card"><div class="card-body gauge-wrap" id="gVolt"></div></div>
 <div class="card"><div class="card-body gauge-wrap" id="gFreq"></div></div>
 <div class="card"><div class="card-body gauge-wrap" id="gRPM"></div></div>
 <div class="card"><div class="card-body gauge-wrap" id="gLoad"><div id="loadSparkWrap"></div></div></div>
</div>

<!-- 3-Phase Electrical + Engine -->
<div class="row r-dual">
 <div class="card">
  <div class="card-hd"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M13 2L3 14h9l-1 8 10-12h-9l1-8z"/></svg><h2>Generator Output</h2></div>
  <div class="card-body">
   <div class="phases">
    <div class="phase ph-a" id="phA"><div class="phase-label" id="lblPhA">Phase A</div><div class="phase-val" id="pv_a">--</div><div class="phase-sub"><span id="pi_a">--</span> A &bull; <span id="pp_a">--</span> kW</div></div>
    <div class="phase ph-b" id="phB"><div class="phase-label" id="lblPhB">Phase B</div><div class="phase-val" id="pv_b">--</div><div class="phase-sub"><span id="pi_b">--</span> A &bull; <span id="pp_b">--</span> kW</div></div>
    <div class="phase ph-c" id="phC"><div class="phase-label" id="lblPhC">Phase C</div><div class="phase-val" id="pv_c">--</div><div class="phase-sub"><span id="pi_c">--</span> A &bull; <span id="pp_c">--</span> kW</div></div>
   </div>
   <table class="dtable" style="margin-top:10px">
    <tr id="llAB"><td class="dlbl" id="lblLLAB">Line-Line AB</td><td class="dval"><span id="v_ab">--</span><span class="dunit">V</span></td></tr>
    <tr id="llBC"><td class="dlbl">Line-Line BC</td><td class="dval"><span id="v_bc">--</span><span class="dunit">V</span></td></tr>
    <tr id="llCA"><td class="dlbl">Line-Line CA</td><td class="dval"><span id="v_ca">--</span><span class="dunit">V</span></td></tr>
    <tr><td class="dlbl">Total Active</td><td class="dval"><span id="v_tkw">--</span><span class="dunit">kW</span></td></tr>
    <tr><td class="dlbl">Reactive</td><td class="dval"><span id="v_kvar">--</span><span class="dunit">kVAR</span></td></tr>
    <tr><td class="dlbl">Apparent</td><td class="dval"><span id="v_kva">--</span><span class="dunit">kVA</span></td></tr>
    <tr><td class="dlbl">Power Factor</td><td class="dval"><span id="v_pf">--</span></td></tr>
   </table>
  </div>
 </div>
 <div class="card">
  <div class="card-hd"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="3"/><path d="M12 1v6m0 6v6m-7.07-3.07l4.24-4.24m5.66-5.66l4.24-4.24M1 12h6m6 0h6m-3.07 7.07l-4.24-4.24m-5.66-5.66L4.93 4.93"/></svg><h2>Engine</h2></div>
  <div class="card-body">
   <table class="dtable">
    <tr><td class="dlbl">Water Temperature</td><td class="dval"><span id="v_wt">--</span><span class="dunit tunit">&#176;C</span></td></tr>
    <tr><td class="dlbl">Oil Pressure</td><td class="dval"><span id="v_op">--</span><span class="dunit punit">kPa</span></td></tr>
    <tr><td class="dlbl">Battery Voltage</td><td class="dval"><span id="v_bv">--</span><span class="dunit">V</span></td></tr>
    <tr><td class="dlbl">Charge Voltage</td><td class="dval"><span id="v_cv">--</span><span class="dunit">V</span></td></tr>
    <tr><td class="dlbl">Engine Speed</td><td class="dval"><span id="v_rpm2">--</span><span class="dunit">RPM</span></td></tr>
    <tr><td class="dlbl">Aux Sensor 1</td><td class="dval"><span id="v_aux">--</span></td></tr>
    <tr><td class="dlbl">Engine State</td><td class="dval"><span id="v_es">--</span></td></tr>
    <tr><td class="dlbl">Auto State</td><td class="dval"><span id="v_as">--</span></td></tr>
   </table>
  </div>
 </div>
</div>

<!-- Alarms -->
<div class="row r-full">
 <div class="card">
  <div class="card-hd"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M10.29 3.86L1.82 18a2 2 0 001.71 3h16.94a2 2 0 001.71-3L13.71 3.86a2 2 0 00-3.42 0z"/><line x1="12" y1="9" x2="12" y2="13"/><line x1="12" y1="17" x2="12.01" y2="17"/></svg><h2>Alarms</h2></div>
  <div class="card-body">
   <div class="ann-summary" id="annSummary"></div>
   <button class="ann-toggle" id="annToggle" onclick="toggleAnnFull()">
    <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><polyline points="6 9 12 15 18 9"/></svg>
    Show all indicators
   </button>
   <div class="ann-full" id="annFull"><div class="ann-grid" id="annPanel"></div></div>
  </div>
 </div>
</div>

<!-- ATS Power Flow -->
<!-- I/O -->
<div class="row r-full">
 <div class="card">
  <div class="card-hd"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><rect x="2" y="3" width="20" height="18" rx="2"/><path d="M8 7h8m-8 4h8m-8 4h5"/></svg><h2>Inputs / Outputs</h2></div>
  <div class="card-body"><div class="io-grid" id="ioPanel"></div></div>
 </div>
</div>
<!-- Battery chargers on the transfer switch (shown only when genset_charger is configured) -->
<div class="row r-full" id="chgSection" style="display:none">
 <div class="card">
  <div class="card-hd"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><rect x="2" y="7" width="17" height="10" rx="2"/><line x1="22" y1="10.5" x2="22" y2="13.5"/><path d="M11 9.5l-2 2.5h3l-2 2.5"/></svg><h2>Chargers</h2><span class="badge badge-unk" id="chgBadge">--</span></div>
  <div class="card-body">
   <div class="chg-status" id="chgStatus">--</div>
   <table class="dtable" id="chgRows"></table>
   <div class="chg-ctl">
    <div class="chg-limit"><span>Limit per charger</span>
     <button class="chg-step" id="chgMinus" onclick="chgStep(-1)" aria-label="Lower the limit by 1 amp">&minus;</button>
     <span class="chg-val"><span id="chgLimit">--</span><span class="dunit">A</span></span>
     <button class="chg-step" id="chgPlus" onclick="chgStep(1)" aria-label="Raise the limit by 1 amp">+</button>
     <span id="chgTotal"></span>
    </div>
    <button class="ex-btn chg-hold" id="chgHold" onclick="chgHold()">Hold charging</button>
   </div>
  </div>
 </div>
</div>
<!-- Ignition module (second Modbus device; shown only when configured) -->
<div class="row r-full" id="ignSection" style="display:none">
 <div class="card">
  <div class="card-hd"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M13 2L3 14h9l-1 8 10-12h-9l1-8z"/></svg><h2>Ignition Module</h2><span class="badge badge-unk" id="ignBadge">--</span></div>
  <div class="card-body">
   <div class="ann-unk" id="ignNote" style="display:none;margin-bottom:12px"></div>
   <div class="ign-grid">
    <table class="dtable">
     <tr><td class="dlbl">Engine Speed</td><td class="dval"><span id="ig_rpm">--</span><span class="dunit">RPM</span></td></tr>
     <tr><td class="dlbl">Ignition Advance</td><td class="dval"><span id="ig_advance">--</span><span class="dunit">&#176;</span></td></tr>
     <tr><td class="dlbl">Dwell</td><td class="dval"><span id="ig_dwell">--</span><span class="dunit">ms</span></td></tr>
     <tr><td class="dlbl">Manifold Pressure</td><td class="dval"><span id="ig_map">--</span><span class="dunit punit">kPa</span></td></tr>
     <tr><td class="dlbl">Barometer</td><td class="dval"><span id="ig_baro">--</span><span class="dunit punit">kPa</span></td></tr>
     <tr><td class="dlbl">Coolant Temperature</td><td class="dval"><span id="ig_coolant">--</span><span class="dunit tunit">&#176;C</span></td></tr>
     <tr><td class="dlbl">Module Temperature</td><td class="dval"><span id="ig_module_temp">--</span><span class="dunit tunit">&#176;C</span></td></tr>
     <tr><td class="dlbl">Battery Voltage</td><td class="dval"><span id="ig_battery">--</span><span class="dunit">V</span></td></tr>
     <tr><td class="dlbl">Sync Losses</td><td class="dval"><span id="ig_sync_loss">--</span></td></tr>
     <tr><td class="dlbl">Engine Run Time</td><td class="dval"><span id="ig_run_time">--</span></td></tr>
    </table>
    <div class="io-grid" id="ignFlags"></div>
    <div class="ign-diag" id="ignDiag"></div>
   </div>
  </div>
 </div>
</div>
<!-- Fuel Level -->
<div class="row r-full" id="fuelSection" style="display:none">
 <div class="card">
  <div class="card-hd"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M3 22V5a2 2 0 012-2h6a2 2 0 012 2v17"/><path d="M13 10h4a2 2 0 012 2v10"/></svg><h2 id="fuelTitle">Fuel Level</h2></div>
  <div class="card-body">
   <div class="fuel-bar-outer"><div class="fuel-bar-inner" id="fuelBar"></div><div class="fuel-bar-text" id="fuelPct">--</div></div>
   <div class="fuel-stats" id="fuelStats">
    <div class="fuel-stat" id="fuelRemainStat">Remaining: <span id="fuelRemain">--</span> <span id="fuelVolUnit">L</span></div>
    <div class="fuel-stat" id="fuelRateStat" style="display:none">Burn Rate: <span id="fuelRate">--</span> <span id="fuelRateUnit">lph</span></div>
    <div class="fuel-stat" id="fuelRuntimeStat">Est. Runtime: <span id="fuelRuntime">--</span> h</div>
    <div class="fuel-stat" id="fuelTankStat">Tank: <span id="fuelTank">--</span> <span id="fuelTankUnit">L</span></div>
    <button class="evtlog-clear" style="margin-left:auto" id="fuelFillBtn" onclick="fillTank()">Mark Filled</button>
   </div>
  </div>
 </div>
</div>
</div><!-- /sec-monitor -->

<div class="section" id="sec-config">
<!-- Board Relays -->
<div class="row r-full" id="relaySection" style="display:none">
 <div class="card">
  <div class="card-hd"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><rect x="1" y="4" width="22" height="16" rx="2"/><path d="M7 8v8m5-8v8m5-8v8"/></svg><h2>Board Relays</h2></div>
  <div class="card-body"><div class="io-grid" id="relayPanel"></div></div>
 </div>
</div>

<!-- Exercise Schedule -->
<div class="row r-full">
 <div class="card">
  <div class="card-hd"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><rect x="3" y="4" width="18" height="18" rx="2"/><path d="M16 2v4M8 2v4M3 10h18"/><path d="M8 14h.01M12 14h.01M16 14h.01M8 18h.01M12 18h.01"/></svg><h2>Exercise Schedule</h2></div>
  <div class="card-body">
   <div class="ex-form" id="exForm">
    <div class="ex-row">
     <div class="ex-toggle">
      <label class="toggle"><input type="checkbox" id="exEnabled"><span class="slider"></span></label>
      <span id="exEnabledLbl">Disabled</span>
     </div>
    </div>
    <div class="ex-field">
     <label>Day</label>
     <select id="exDay">
      <option value="0">Sunday</option><option value="1">Monday</option><option value="2">Tuesday</option>
      <option value="3">Wednesday</option><option value="4">Thursday</option><option value="5">Friday</option>
      <option value="6">Saturday</option><option value="7">Every Day</option>
     </select>
    </div>
    <div class="ex-field">
     <label>Duration (minutes)</label>
     <input type="number" id="exDuration" min="1" max="120" value="15">
    </div>
    <div class="ex-field">
     <label>Hour (0-23)</label>
     <input type="number" id="exHour" min="0" max="23" value="10">
    </div>
    <div class="ex-field">
     <label>Minute (0-59)</label>
     <input type="number" id="exMinute" min="0" max="59" value="0">
    </div>
    <div class="ex-row">
     <div class="ex-toggle">
      <label class="toggle"><input type="checkbox" id="exXfer"><span class="slider"></span></label>
      <span>Transfer Load During Exercise</span>
     </div>
    </div>
    <div class="ex-btns">
     <button class="ex-btn ex-btn-save" onclick="saveExercise()">Save</button>
     <button class="ex-btn ex-btn-run" id="exRunBtn" onclick="runExercise()">Run Now</button>
     <button class="ex-btn ex-btn-stop" id="exStopBtn" onclick="stopExercise()" style="display:none">Stop</button>
    </div>
    <div class="ex-status" id="exStatus">
     <span class="ex-st-label">Status:</span><span class="ex-st-value" id="exState">Idle</span>
     <span class="ex-st-label" style="margin-left:16px">Last Run:</span><span class="ex-st-value" id="exLastRun">Never</span>
     <span class="ex-st-label" style="margin-left:16px" id="exNextLabel">Next:</span><span class="ex-st-value" id="exNext">--</span>
    </div>
   </div>
  </div>
 </div>
</div>

<!-- Relay Thermostat -->
<div class="row r-full" id="thermostatSection" style="display:none">
 <div class="card">
  <div class="card-hd"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M14 14.76V3.5a2.5 2.5 0 00-5 0v11.26a4.5 4.5 0 105 0z"/></svg><h2>Relay Thermostat</h2></div>
  <div class="card-body">
   <div id="thermostatPanel"></div>
   <div style="margin-top:12px;text-align:right">
    <button class="ex-btn ex-btn-save" onclick="saveThermostat()">Save</button>
   </div>
  </div>
 </div>
</div>
<!-- Maintenance Tracker -->
<div class="row r-full" id="maintSection" style="display:none">
 <div class="card">
  <div class="card-hd"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M14.7 6.3a1 1 0 000 1.4l1.6 1.6a1 1 0 001.4 0l3.77-3.77a6 6 0 01-7.94 7.94l-6.91 6.91a2.12 2.12 0 01-3-3l6.91-6.91a6 6 0 017.94-7.94l-3.76 3.76z"/></svg><h2>Maintenance Tracker</h2></div>
  <div class="card-body">
   <div id="maintList"></div>
  </div>
 </div>
</div>
<!-- Config Export / Import -->
<div class="row r-full">
 <div class="card">
  <div class="card-hd"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M21 15v4a2 2 0 01-2 2H5a2 2 0 01-2-2v-4"/><polyline points="7 10 12 15 17 10"/><line x1="12" y1="15" x2="12" y2="3"/></svg><h2>Backup &amp; Restore</h2></div>
  <div class="card-body">
   <p style="font-size:.72rem;color:var(--dim);margin:0 0 10px">Export or import all configuration: exercise schedule, thermostat, maintenance tracker, and fuel settings.</p>
   <div class="maint-toolbar">
    <button onclick="exportAllConfig()">Export All Config</button>
    <button onclick="document.getElementById('cfgFileIn').click()">Import All Config</button>
    <input type="file" id="cfgFileIn" accept=".json" onchange="importAllConfig(event)">
   </div>
  </div>
 </div>
</div>
</div><!-- /sec-config -->

<div class="section" id="sec-controller">
<div class="row r-full">
 <div class="card">
  <div class="card-hd">
   <svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><rect x="4" y="4" width="16" height="16" rx="2"/><path d="M9 9h6v6H9z"/><path d="M9 1v3M15 1v3M9 20v3M15 20v3M20 9h3M20 15h3M1 9h3M1 15h3"/></svg>
   <h2>Controller Parameters</h2>
   <div style="margin-left:auto;display:flex;gap:8px;align-items:center">
    <span class="cfg-status" id="cfgStatus"></span>
    <button class="ex-btn ex-btn-save" onclick="loadCfg()">Read from Controller</button>
   </div>
  </div>
  <div class="card-body" id="cfgBody">
   <p class="cfg-hint" id="cfgHint">Click <b>Read from Controller</b> to fetch the HSC941 parameter block over Modbus.</p>
   <div id="cfgContent"></div>
  </div>
 </div>
</div>
</div><!-- /sec-controller -->

<div class="section" id="sec-history">
<!-- Runtime -->
<div class="row r-full">
 <div class="card">
  <div class="card-hd"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="10"/><path d="M12 6v6l4 2"/></svg><h2>Runtime &amp; Totals</h2></div>
  <div class="card-body">
   <div class="runtime-row">
    <div class="runtime-item"><div class="runtime-val" id="rt_hrs">--</div><div class="runtime-lbl">Total Hours</div></div>
    <div class="runtime-item"><div class="runtime-val" id="rt_starts">--</div><div class="runtime-lbl">Total Starts</div></div>
    <div class="runtime-item"><div class="runtime-val" id="rt_kwh">--</div><div class="runtime-lbl">Total kWh</div></div>
    <div class="runtime-item"><div class="runtime-val" id="rt_fw">--</div><div class="runtime-lbl">Firmware</div></div>
    <div class="runtime-item"><div class="runtime-val" id="rt_hw">--</div><div class="runtime-lbl">Hardware</div></div>
   </div>
  </div>
 </div>
</div>
<!-- Battery Voltage -->
<div class="row r-full">
 <div class="card">
  <div class="card-hd"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><rect x="1" y="6" width="18" height="12" rx="2"/><line x1="23" y1="10" x2="23" y2="14"/></svg><h2>Battery Voltage</h2></div>
  <div class="batt-card-body">
   <div class="batt-hdr">
    <div><div class="batt-now" id="battNow">--</div><div class="batt-now-lbl">Current</div></div>
    <div class="batt-stats">
     <div class="batt-stat"><div class="batt-stat-val" style="color:var(--cyan)" id="battMin">--</div><div class="batt-stat-lbl">Min</div></div>
     <div class="batt-stat"><div class="batt-stat-val" style="color:var(--dim)" id="battAvg">--</div><div class="batt-stat-lbl">Avg</div></div>
     <div class="batt-stat"><div class="batt-stat-val" style="color:var(--orange)" id="battMax">--</div><div class="batt-stat-lbl">Max</div></div>
    </div>
   </div>
   <div class="batt-spark-wrap" id="battSparkWrap"></div>
  </div>
 </div>
</div>
<!-- Runtime History -->
<div class="row r-full">
 <div class="card">
  <div class="card-hd"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M18 20V10"/><path d="M12 20V4"/><path d="M6 20v-6"/></svg><h2>Runtime History</h2></div>
  <div class="card-body"><svg id="runtimeChart" width="100%" height="140" style="display:block"></svg></div>
 </div>
</div>
<!-- Event Log -->
<div class="row r-full">
 <div class="card">
  <div class="card-hd"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M14 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V8z"/><polyline points="14 2 14 8 20 8"/><line x1="16" y1="13" x2="8" y2="13"/><line x1="16" y1="17" x2="8" y2="17"/></svg><h2>Event Log</h2></div>
  <div class="card-body">
   <div class="evtlog-bar">
    <span class="evtlog-count" id="evtCount"></span>
    <div style="display:flex;gap:8px">
     <button class="evtlog-clear" onclick="exportCSV()">Export CSV</button>
     <button class="evtlog-clear" onclick="clearEventLog()">Clear Log</button>
    </div>
   </div>
   <div id="evtlogWrap" class="evtlog-wrap">
    <div class="evtlog-empty" id="evtEmpty">No events recorded</div>
   </div>
  </div>
 </div>
</div>
</div><!-- /sec-history -->
</main>

<!-- FAB Controls (mobile) -->
<div class="fab-wrap" id="fabWrap">
 <button class="fab-toggle" id="fabToggle" onclick="toggleFab()" aria-label="Generator controls" aria-expanded="false">
  <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5"><polygon points="13 2 3 14 12 14 11 22 21 10 12 10"/></svg>
 </button>
 <div class="fab-menu" id="fabMenu">
  <div class="fab-item"><span class="fab-label" aria-hidden="true">Start</span><button aria-label="Start" class="fab-item-btn btn-start" onclick="cmd(0);closeFab()"><svg viewBox="0 0 24 24" fill="currentColor"><polygon points="6,3 20,12 6,21"/></svg></button></div>
  <div class="fab-item"><span class="fab-label" aria-hidden="true">Stop</span><button aria-label="Stop" class="fab-item-btn btn-stop" onclick="cmd(1);closeFab()"><svg viewBox="0 0 24 24" fill="currentColor"><rect x="5" y="5" width="14" height="14" rx="2"/></svg></button></div>
  <div class="fab-item"><span class="fab-label" aria-hidden="true">Auto</span><button aria-label="Auto" class="fab-item-btn btn-auto" onclick="cmd(3);closeFab()"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5"><path d="M23 4v6h-6"/><path d="M1 20v-6h6"/><path d="M3.51 9a9 9 0 0114.85-3.36L23 10M1 14l4.64 4.36A9 9 0 0020.49 15"/></svg></button></div>
  <div class="fab-item"><span class="fab-label" aria-hidden="true">Manual</span><button aria-label="Manual" class="fab-item-btn btn-manual" onclick="cmd(4);closeFab()"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M18 11V6a2 2 0 00-4 0"/><path d="M14 10V4a2 2 0 00-4 0v6"/><path d="M10 9.5V5a2 2 0 00-4 0v9"/><path d="M18 11a2 2 0 014 0v3a8 8 0 01-8 8h-2c-2.5 0-3.8-.5-5.5-2L4 16.5a2 2 0 013-2.5L8 15"/></svg></button></div>
  <div class="fab-item"><span class="fab-label" aria-hidden="true">Xfer On</span><button aria-label="Transfer to generator" class="fab-item-btn btn-gen-on" onclick="cmd(6);closeFab()"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round"><path d="M18.36 6.64A9 9 0 0120.77 15"/><path d="M5.64 6.64A9 9 0 003.23 15"/><circle cx="12" cy="20" r="1"/><path d="M12 2v10"/></svg></button></div>
  <div class="fab-item"><span class="fab-label" aria-hidden="true">Xfer Off</span><button aria-label="Transfer to mains" class="fab-item-btn btn-gen-off" onclick="cmd(5);closeFab()"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round"><path d="M18.36 6.64A9 9 0 0120.77 15"/><path d="M5.64 6.64A9 9 0 003.23 15"/><circle cx="12" cy="20" r="1"/><line x1="12" y1="2" x2="12" y2="4"/><line x1="4" y1="6" x2="18" y2="16"/></svg></button></div>
  <div class="fab-item"><span class="fab-label" aria-hidden="true">Reset</span><button aria-label="Reset faults" class="fab-item-btn btn-reset" onclick="cmd(7);closeFab()"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5"><polyline points="1 4 1 10 7 10"/><path d="M3.51 15a9 9 0 102.13-9.36L1 10"/></svg></button></div>
 </div>
</div>

<!-- Confirm Modal -->
<div class="modal-overlay" id="confirmModal">
 <div class="modal" role="dialog" aria-modal="true" aria-labelledby="modalTitle" aria-describedby="modalMsg">
  <h3 id="modalTitle">Confirm</h3>
  <p id="modalMsg">Are you sure?</p>
  <div class="modal-pin" id="modalPinRow" hidden><label for="modalPin">Settings PIN</label><input id="modalPin" type="password" inputmode="numeric" maxlength="8" autocomplete="off"></div>
  <div class="modal-btns">
   <button class="m-cancel" id="modalCancel" onclick="closeModal()">Cancel</button>
   <button class="m-confirm" id="modalOk" onclick="modalConfirm()">Confirm</button>
  </div>
 </div>
</div>

<!-- PIN Lock Modal -->
<div class="pin-ov" id="pinOverlay">
 <div class="pin-box" role="dialog" aria-modal="true" aria-labelledby="pinTitle" aria-describedby="pinSub">
  <h3 id="pinTitle">Enter PIN</h3>
  <div class="pin-sub" id="pinSub">PIN required for control actions</div>
  <div class="pin-dg">
   <input type="tel" maxlength="1" id="pin0" inputmode="numeric" autocomplete="off" aria-label="PIN digit 1 of 4" oninput="pinAdv(this,1)" onkeydown="pinBk(event,0)">
   <input type="tel" maxlength="1" id="pin1" inputmode="numeric" autocomplete="off" aria-label="PIN digit 2 of 4" oninput="pinAdv(this,2)" onkeydown="pinBk(event,1)">
   <input type="tel" maxlength="1" id="pin2" inputmode="numeric" autocomplete="off" aria-label="PIN digit 3 of 4" oninput="pinAdv(this,3)" onkeydown="pinBk(event,2)">
   <input type="tel" maxlength="1" id="pin3" inputmode="numeric" autocomplete="off" aria-label="PIN digit 4 of 4" oninput="pinAdv(this,null)" onkeydown="pinBk(event,3)">
  </div>
  <div class="pin-btns">
   <button class="pin-cn" onclick="closePinModal()">Cancel</button>
   <button class="pin-ok" id="pinOkBtn" onclick="pinOk()">Unlock</button>
  </div>
  <div class="pin-msg" id="pinMsg" role="alert"></div>
 </div>
</div>

<!-- Toast -->
<div class="toast" id="toast" role="status" aria-live="polite"></div>

<script>
/* ── Theme toggle ── */
let darkTheme=localStorage.getItem('theme')!=='light';
function applyThemeMode(){document.documentElement.setAttribute('data-theme',darkTheme?'dark':'light');const b=document.getElementById('themeBtn');if(b)b.innerHTML=darkTheme?'&#9790;':'&#9728;';const m=document.querySelector('meta[name="theme-color"]');if(m)m.content=darkTheme?'#0c0e14':'#f0f2f5';}
function toggleTheme(){darkTheme=!darkTheme;localStorage.setItem('theme',darkTheme?'dark':'light');applyThemeMode();}
applyThemeMode();
/* ── Temperature unit toggle ── */
let useFahr=localStorage.getItem('tempUnit')==='F';
function cToF(c){return c*9/5+32;}
function tempVal(c,d){if(c==null)return'--';const v=useFahr?cToF(c):c;return v.toFixed(d!=null?d:1);}
function tempUnit(){return useFahr?'\u00b0F':'\u00b0C';}
function toggleUnit(){useFahr=!useFahr;localStorage.setItem('tempUnit',useFahr?'F':'C');document.getElementById('unitToggle').textContent=useFahr?'\u00b0F':'\u00b0C';updateTempUnits();if(lastData)update(lastData);if(thData&&thData.length)renderThermostat();}
function updateTempUnits(){document.querySelectorAll('.tunit').forEach(e=>{e.innerHTML=useFahr?'&deg;F':'&deg;C';});}
/* \u2500\u2500 Pressure unit toggle \u2500\u2500 */
let usePsi=localStorage.getItem('pressUnit')==='PSI';
function kPaToPsi(kpa){return kpa*0.14503773773;}
function pressVal(kpa,d){if(kpa==null)return'--';const v=usePsi?kPaToPsi(kpa):kpa;return v.toFixed(d!=null?d:(usePsi?1:0));}
function pressUnit(){return usePsi?'PSI':'kPa';}
function togglePress(){usePsi=!usePsi;localStorage.setItem('pressUnit',usePsi?'PSI':'kPa');document.getElementById('pressToggle').textContent=usePsi?'PSI':'kPa';updatePressUnits();if(lastData)update(lastData);}
function updatePressUnits(){document.querySelectorAll('.punit').forEach(e=>{e.textContent=usePsi?'PSI':'kPa';});}
let lastData=null;
{const b=document.getElementById('unitToggle');if(b)b.textContent=useFahr?'\u00b0F':'\u00b0C';}
{const p=document.getElementById('pressToggle');if(p)p.textContent=usePsi?'PSI':'kPa';}

/* ── SVG Gauge factory ── */
function mkGauge(containerId,label,unit,min,max,color,decimals){
 const R=58,C=2*Math.PI*R,arc=0.75,len=C*arc;
 const rot=360*(1-arc)/2+90;
 const el=document.getElementById(containerId);
 el.innerHTML=`
  <svg class="gauge-svg" viewBox="0 0 140 140">
   <circle class="gauge-track" cx="70" cy="70" r="${R}" stroke-dasharray="${len} ${C}" transform="rotate(${rot} 70 70)"/>
   <circle class="gauge-fill" cx="70" cy="70" r="${R}" stroke="${color}" stroke-dasharray="0 ${C}" transform="rotate(${rot} 70 70)" id="gf_${containerId}"/>
   <text class="gauge-center" x="70" y="66" id="gv_${containerId}">--</text>
   <text class="gauge-unit" x="70" y="92">${unit}</text>
  </svg>
  <div class="gauge-label">${label}</div>
  <div class="gauge-range">${min} &ndash; ${max} ${unit}</div>`;
 return{
  set(v){
   const pct=v===null?0:Math.max(0,Math.min(1,(v-min)/(max-min)));
   const o=len-(pct*len);
   const fill=document.getElementById('gf_'+containerId);
   const txt=document.getElementById('gv_'+containerId);
   if(fill){fill.style.strokeDasharray=len+' '+C;fill.style.strokeDashoffset=o;}
   if(txt)txt.textContent=v===null?'--':v.toFixed(decimals||0);
  }
 };
}

/* ── Status sentence ── */
const ENG_STATES=['Standby','Preheat','Fuel Output','Crank','Crank Rest','Safety On','Start Idle','Warming Up','Wait On-load','Running','Cooling','Stop Idle','ETS','Wait Stop','Stop Fail'];
// Returns {t:tone,h:headline,p:detail}. Tone: ok | w | sd | idle (healthy, at rest) | unk.
function statusOf(live,d,s,b,sdL,wL){
 if(!live)return{t:'unk',h:d.connected?'Connecting to the controller':'No contact with the controller',
  p:(d.connected?'Waiting for the first reading.':(d.link_error?d.link_error+'. ':'')+'Readings and alarms are not shown until it is back.')};
 const short=l=>l.replace(/ (SD|Warning)\b/,'').replace(/ \((calc|input)\)/,'');
 const more=L=>L.length>1?', and '+(L.length-1)+' more':'';
 const mode=b.auto_mode?'Auto':b.manual_mode?'Manual':b.stop_mode?'Stop':'';
 const mains=d.mains_ok===false?'Mains power is down.':'';
 const es=s.eng_status!=null?Math.floor(s.eng_status):null;
 const ph=es==null?(s.rpm>100?'run':'off'):es===0?'off':es<=4?'start':es<=9?'run':'stop';
 const join=a=>a.filter(Boolean).join(' ');
 if(b.estop)return{t:'sd',h:'Emergency stop is active',p:'The engine cannot run until the emergency stop is released and faults are reset.'};
 if(sdL.length)return{t:'sd',h:'Shut down: '+short(sdL[0])+more(sdL),p:join(['The controller stopped the engine on a fault. Clear the cause, then reset faults.',wL.length?'Also '+wL.length+(wL.length>1?' warnings.':' warning.'):'',mains])};
 const warn=wL.length?short(wL[0])+more(wL):'';
 if(ph==='run'||ph==='start'||ph==='stop'){
  const load=s.total_kw!=null?s.total_kw.toFixed(1)+' kW'+(s.load_pct!=null?', '+Math.round(s.load_pct)+'% load.':'.'):'';
  const h=ph==='start'?'Starting':ph==='stop'?'Stopping':b.on_load?'Running and carrying the load':'Running, not carrying the load';
  return{t:warn?'w':'ok',h:warn?(ph==='run'?'Running':h)+', with a warning: '+warn:h,
   p:join([mode?mode+' mode.':'',ph==='run'?(b.on_load?load:''):'Engine: '+(ENG_STATES[es]||es)+'.',mains])};
 }
 const self=mode==='Auto'?'It will start by itself if mains power fails.':'It will not start by itself if mains power fails.';
 const h=mode==='Auto'?'Standing by in Auto':mode==='Manual'?'Stopped, in Manual':mode==='Stop'?'Stopped, in Stop mode':'Stopped';
 return{t:warn||mode!=='Auto'?'w':'idle',h:warn?h+', with a warning: '+warn:h,p:join([self,mains])};
}
function setStatus(st){
 const band=document.getElementById('stBand');if(!band)return;
 band.className='st-band '+(st.t==='idle'||st.t==='unk'?'':st.t);
 document.getElementById('stLamp').className='lamp '+({ok:'green',idle:'green',w:'amber',sd:'red'}[st.t]||'off');
 const h=document.getElementById('stHead');if(h.textContent!==st.h)h.textContent=st.h;
 document.getElementById('stSub').textContent=st.p||'';
}
const G={};
function initGauges(){
 G.volt=mkGauge('gVolt','Voltage','V',0,500,'#60a5fa',0);
 G.freq=mkGauge('gFreq','Frequency','Hz',0,65,'#a78bfa',1);
 G.rpm=mkGauge('gRPM','Engine RPM','RPM',0,2000,'#f59e0b',0);
 G.load=mkGauge('gLoad','Load','%',0,120,'#22c55e',1);
}

/* ── Annunciator definitions ── */
const ANN=[
 {k:'alarm',l:'Common Alarm',t:'sd'},{k:'warning',l:'Common Warning',t:'w'},{k:'shutdown',l:'Common Shutdown',t:'sd'},
 {k:'estop',l:'Emergency Stop',t:'sd'},{k:'overspeed_sd',l:'Overspeed',t:'sd'},{k:'underspeed_sd',l:'Underspeed',t:'sd'},
 {k:'loss_speed_sd',l:'Speed Signal Loss',t:'sd'},{k:'overfreq_sd',l:'Over-Frequency',t:'sd'},{k:'underfreq_sd',l:'Under-Frequency',t:'sd'},
 {k:'overvolt_sd',l:'Over-Voltage',t:'sd'},{k:'undervolt_sd',l:'Under-Voltage',t:'sd'},{k:'overcurr_sd',l:'Over-Current',t:'sd'},
 {k:'crank_fail_sd',l:'Crank Failure',t:'sd'},{k:'hi_temp_sd_in',l:'High Temp SD (input)',t:'sd'},{k:'lo_op_sd_in',l:'Low Oil Press SD (input)',t:'sd'},
 {k:'hi_temp_sd',l:'High Temp SD (calc)',t:'sd'},{k:'lo_op_sd',l:'Low Oil Press SD (calc)',t:'sd'},
 {k:'no_gen_sd',l:'No Generator',t:'sd'},{k:'ext_sd',l:'External Shutdown',t:'sd'},
 {k:'lo_fuel_sd_in',l:'Low Fuel SD',t:'sd'},{k:'lo_cool_sd_in',l:'Low Coolant SD',t:'sd'},
 {k:'lo_oil_sd_in',l:'Low Oil Level SD',t:'sd'},{k:'temp_open_sd',l:'Temp Sensor Open SD',t:'sd'},
 {k:'op_open_sd',l:'O.P. Sensor Open SD',t:'sd'},{k:'aux_open_sd',l:'Aux Sensor Open SD',t:'sd'},{k:'aux_sd',l:'Aux Sensor SD',t:'sd'},
 {k:'hi_temp_w_in',l:'High Temp Warning (input)',t:'w'},{k:'lo_op_w_in',l:'Low Oil Press Warning (input)',t:'w'},
 {k:'hi_temp_w',l:'High Temp Warning (calc)',t:'w'},{k:'lo_op_w',l:'Low Oil Press Warning (calc)',t:'w'},
 {k:'stop_fail_w',l:'Stop Failure',t:'w'},{k:'lo_fuel_w_in',l:'Low Fuel Warning',t:'w'},
 {k:'charge_fail_w',l:'Charge Failure',t:'w'},{k:'batt_uv_w',l:'Battery Under-Voltage',t:'w'},{k:'batt_ov_w',l:'Battery Over-Voltage',t:'w'},
 {k:'ext_w',l:'External Warning',t:'w'},{k:'loss_speed_w',l:'Speed Signal Loss Warning',t:'w'},
 {k:'lo_cool_w_in',l:'Low Coolant Warning',t:'w'},{k:'temp_open_w',l:'Temp Sensor Open',t:'w'},
 {k:'op_open_w',l:'O.P. Sensor Open',t:'w'},{k:'aux_open_w',l:'Aux Sensor Open',t:'w'},{k:'aux_w',l:'Aux Sensor Warning',t:'w'}
];
const IOS=[
 {g:'Status'},
 {k:'on_load',l:'Xfer Closed',c:'green'},{k:'auto_mode',l:'Auto Mode',c:'blue'},{k:'manual_mode',l:'Manual Mode',c:'amber'},
 {k:'stop_mode',l:'Stop Mode',c:'red'},{k:'estop_in',l:'E-Stop Input',c:'red'},
 {g:'Relays'},
 {k:'start_relay',l:'Start Relay',c:'green'},{k:'fuel_relay',l:'Fuel Relay',c:'green'},
 {g:'Digital Inputs'},
 {k:'aux_in1',l:'Aux Input 1',c:'blue'},{k:'aux_in2',l:'Aux Input 2',c:'blue'},{k:'aux_in3',l:'Aux Input 3',c:'blue'},
 {k:'aux_in4',l:'Aux Input 4',c:'blue'},{k:'aux_in5',l:'Aux Input 5',c:'blue'},{k:'aux_in6',l:'Aux Input 6',c:'blue'},
 {g:'Flex Relay Outputs'},
 {k:'aux_out1',l:'Aux Output 1',c:'green'},{k:'aux_out2',l:'Aux Output 2',c:'green'},
 {k:'aux_out3',l:'Aux Output 3',c:'green'},{k:'aux_out4',l:'Aux Output 4',c:'green'}
];

function initPanels(){
 let ah='';
 ANN.forEach(a=>{ah+=`<div class="ann" id="ann_${a.k}"><span class="lamp off" id="lmp_${a.k}"></span><span>${a.l}</span></div>`;});
 document.getElementById('annPanel').innerHTML=ah;
 let ih='';
 IOS.forEach(io=>{if(io.g){ih+=`<div class="io-subhd">${io.g}</div>`;return;}ih+=`<div class="io-item off-state" id="io_${io.k}"><span class="lamp off" id="iol_${io.k}"></span><span class="io-lbl">${io.l}</span><span class="io-state">OFF</span></div>`;});
 document.getElementById('ioPanel').innerHTML=ih;
 let gh='';
 IGN_FLAGS.forEach(io=>{if(io.g){gh+=`<div class="io-subhd">${io.g}</div>`;return;}gh+=`<div class="io-item off-state" id="ign_${io.k}"><span class="lamp off"></span><span class="io-lbl">${io.l}</span><span class="io-state">--</span></div>`;});
 document.getElementById('ignFlags').innerHTML=gh;
}
/* Ignition module: a second Modbus device with its own link state. The card
   stays hidden until the status payload carries an "ignition" block. */
const IGN_FLAGS=[
 {k:'running',l:'Running',c:'green'},{k:'cranking',l:'Cranking',c:'blue'},
 {k:'full_sync',l:'Full Sync',c:'green'},{k:'half_sync',l:'Half Sync',c:'blue'},
 {k:'soft_limiter',l:'Soft Limiter',c:'amber'},{k:'second_table',l:'Second Spark Table',c:'blue'},
 {k:'test_mode',l:'Hardware Test Mode',c:'amber'},
 {g:'Engine Protection'},
 {k:'prot_rpm',l:'RPM Limit',c:'red'},{k:'prot_coolant',l:'Coolant',c:'red'},{k:'prot_oil',l:'Oil',c:'red'},
 {k:'prot_boost',l:'Boost',c:'red'},{k:'prot_afr',l:'AFR',c:'red'},{k:'io_error',l:'I/O Pin Error',c:'red'}
];
/* ── Chargers (genset_charger) ── */
const CHG_BADGE={house:['HOUSE POWER','unk'],transfer:['PAUSED','unk'],starting:['STARTING','conn'],charging:['CHARGING','conn'],
 reduced:['REDUCED','unk'],held:['HELD','unk'],link_lost:['LINK LOST','disc'],offline:['OFFLINE','disc'],no_response:['NO REPLY','disc'],no_ac:['NO AC','disc']};
let chgSeen=false,chgLast=null,chgWant=null,chgWantUntil=0,chgTimer=null;
function chgNum(v,d){return v==null?'\u2014':v.toFixed(d);}
function updateChargers(c){
 const sec=document.getElementById('chgSection');if(!sec)return;
 if(!c){if(!chgSeen)return;c={status:'offline',text:'No contact with the monitor',hold:false,limit:null,chargers:[]};}
 chgSeen=true;chgLast=c;sec.style.display='';
 const b=CHG_BADGE[c.status]||['--','unk'],bd=document.getElementById('chgBadge');
 bd.textContent=b[0];bd.className='badge badge-'+b[1];
 let st=esc(c.text||'');
 if(c.reduced_to!=null)st+='<span>Limited to '+c.reduced_to+' A per charger until the frequency recovers.</span>';
 else if(c.status==='house')st+='<span>The chargers are left as they are set. They are sequenced only around a generator run.</span>';
 else if(c.status==='transfer')st+='<span>Paused so the transfer switch moves without load.</span>';
 else if(c.status==='starting')st+='<span>The chargers are released one at a time.</span>';
 document.getElementById('chgStatus').innerHTML=st;
 let rows='',volt=null;
 (c.chargers||[]).forEach(function(g){
  let val,sub='';
  if(!g.online)val='offline';
  else if(!g.ac)val='no AC';
  else{val=chgNum(g.power,0)+'<span class="dunit">W</span> \u00a0 '+chgNum(g.current,1)+'<span class="dunit">A</span>';
   if(g.voltage!=null&&volt==null)volt=g.voltage;}
  if(g.online){
   if(!g.responding)sub='not responding';
   else if(g.error&&g.error!=='none')sub=g.error;
   else if(g.paused)sub=g.hold_reason&&g.hold_reason!=='none'?g.hold_reason:'paused';
   else if(g.state)sub=g.state.toLowerCase();}
  rows+='<tr><td class="dlbl">Charger '+esc(g.name)+(sub?'<span class="chg-sub">'+esc(sub)+'</span>':'')+'</td><td class="dval">'+val+'</td></tr>';});
 rows+='<tr><td class="dlbl">Battery Voltage</td><td class="dval">'+chgNum(volt,2)+'<span class="dunit">V</span></td></tr>';
 document.getElementById('chgRows').innerHTML=rows;
 if(chgWant!=null&&(c.limit===chgWant||Date.now()>chgWantUntil))chgWant=null;
 const lim=chgWant!=null?chgWant:c.limit,n=(c.chargers||[]).length;
 document.getElementById('chgLimit').textContent=lim==null?'\u2014':lim;
 document.getElementById('chgTotal').textContent=lim==null||n<2?'':'('+(lim*n)+' A total)';
 const live=c.status!=='offline'&&lim!=null;
 document.getElementById('chgMinus').disabled=!live||lim<=c.min;
 document.getElementById('chgPlus').disabled=!live||lim>=c.max;
 const hb=document.getElementById('chgHold');
 hb.disabled=c.status==='offline';hb.textContent=c.hold?'Release hold':'Hold charging';hb.className='ex-btn chg-hold'+(c.hold?' on':'');
}
function chgPost(body,what){
 fetch('/api/charger',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)})
 .then(r=>r.json()).then(d=>{if(!d.ok)toast(what+' failed: '+(d.error||'not accepted'),'err',7000);setTimeout(poll,500);})
 .catch(()=>toast(what+' failed: no contact with the monitor','err',7000));
}
function chgStep(d){
 if(requirePin(function(){chgStep(d);}))return;
 const c=chgLast;if(!c||c.limit==null)return;
 let v=(chgWant!=null?chgWant:c.limit)+d;v=Math.max(c.min,Math.min(c.max,v));
 chgWant=v;chgWantUntil=Date.now()+8000;updateChargers(c);
 clearTimeout(chgTimer);chgTimer=setTimeout(function(){chgPost({limit:chgWant},'Limit');},600);
}
function chgHold(){
 const c=chgLast;if(!c)return;
 if(c.hold)askConfirm({title:'Release the hold',msg:'The chargers are released and charge whenever they have power. On the generator they start one at a time.',ok:'Release',pin:true,run:()=>chgPost({hold:false},'Release')});
 else askConfirm({title:'Hold charging',msg:'The chargers are paused and stay paused until you release the hold.',ok:'Hold',pin:true,run:()=>chgPost({hold:true},'Hold')});
}
let ignSeen=false;
function ignDur(s){if(s==null)return'--';s=Math.floor(s);const d=Math.floor(s/86400),h=Math.floor(s%86400/3600),m=Math.floor(s%3600/60);
 return d?d+'d '+h+'h':h?h+'h '+m+'m':m?m+'m '+(s%60)+'s':s+'s';}
function updateIgnition(g){
 const sec=document.getElementById('ignSection');if(!sec)return;
 if(!g){if(!ignSeen)return;g={connected:false,status:'No contact with the monitor'};}
 ignSeen=true;sec.style.display='';
 const on=!!g.connected,bd=document.getElementById('ignBadge'),note=document.getElementById('ignNote');
 if(on){bd.textContent='ONLINE';bd.className='badge badge-conn';}
 else if(g.off){bd.textContent='OFF';bd.className='badge badge-unk';}
 else if(g.status==='Waiting for first reading'){bd.textContent='CONNECTING';bd.className='badge badge-unk';}
 else{bd.textContent='OFFLINE';bd.className='badge badge-disc';}
 if(on){note.style.display='none';}
 else{
  const why=g.map_version!=null?'It reports register map version '+g.map_version+', which this firmware cannot decode':(g.status||'Not answering');
  note.style.display='';
  note.innerHTML='<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"><circle cx="12" cy="12" r="10"/><path d="M9.1 9a3 3 0 015.8 1c0 2-3 2.5-3 4.5"/><line x1="12" y1="17.5" x2="12.01" y2="17.5"/></svg><div>'+(g.off?'Ignition module is off<span>It has power only while the engine is starting or running, and is not read until then.</span>':'Ignition module not readable<span>'+esc(why)+'. Its readings are not shown until it answers.</span>')+'</div>';
 }
 const set=(id,t)=>{const e=document.getElementById(id);if(e)e.textContent=t;};
 const n=(v,d)=>on&&v!=null?v.toFixed(d):'--';
 set('ig_rpm',n(g.rpm,0));set('ig_advance',n(g.advance,0));set('ig_dwell',n(g.dwell,2));
 set('ig_map',on?pressVal(g.map,usePsi?1:0):'--');set('ig_baro',on?pressVal(g.baro,usePsi?1:0):'--');
 set('ig_coolant',on?tempVal(g.coolant,0):'--');set('ig_module_temp',on?tempVal(g.module_temp,0):'--');
 set('ig_battery',n(g.battery,1));set('ig_sync_loss',n(g.sync_loss,0));set('ig_run_time',on?ignDur(g.run_time):'--');
 const fl=on?(g.flags||{}):{};
 IGN_FLAGS.forEach(io=>{if(io.g)return;const row=document.getElementById('ign_'+io.k);if(!row)return;const v=!!fl[io.k];
  row.className='io-item '+(v?'on-'+io.c:'off-state');
  row.querySelector('.lamp').className='lamp '+(v?io.c:'off');
  row.querySelector('.io-state').textContent=on?(v?'ON':'OFF'):'--';});
 const dg=document.getElementById('ignDiag');
 if(dg)dg.textContent='Modbus unit '+(g.address!=null?g.address:'--')+(on?' \u00b7 powered for '+ignDur(g.uptime)+' \u00b7 '+n(g.loops,0)+' loops/s \u00b7 '+n(g.free_ram,0)+' bytes free \u00b7 bus: '+n(g.frames,0)+' frames heard, '+n(g.replies,0)+' answered, '+n(g.exceptions,0)+' rejected':'');
}

/* ── Formatters ── */
function f(v,d){if(v===null||v===undefined)return'--';return typeof v==='number'?v.toFixed(d!==undefined?d:(v>=100?0:v>=10?1:2)):String(v);}

/* ── State update ── */
function update(d){
 if(!d)return;
 lastData=d;
 // "live" = the device holds current readings. Without it every status flag
 // in the payload is a default, not a fact, so nothing below may read as
 // "off", "clear" or "normal".
 const live=d.online!==undefined?!!d.online:!!d.connected;
 if(live){lostAt=null;}else if(wasLive){lostAt=new Date();}
 wasLive=live;
 // Connection
 const cb=document.getElementById('connBadge');
 if(live){cb.textContent='ONLINE';cb.className='badge badge-conn';}
 else if(d.connected){cb.textContent='CONNECTING';cb.className='badge badge-unk';}
 else{cb.innerHTML='OFFLINE'+(d.link_error?'<span class="badge-why">: '+esc(d.link_error)+'</span>':'');cb.className='badge badge-disc';}
 // Mode
 const mb=document.getElementById('modeBadge');const b=live?(d.binary||{}):{};
 mb.style.display=live?'':'none';
 if(b.auto_mode){mb.textContent='AUTO';mb.className='badge badge-auto';}
 else if(b.manual_mode){mb.textContent='MANUAL';mb.className='badge badge-manual';}
 else if(b.stop_mode){mb.textContent='STOP';mb.className='badge badge-stop';}
 else{mb.textContent='---';mb.className='badge badge-mode';}
 const s=live?(d.sensors||{}):{};
 setControlsLive(live);
 trackPending(live,s,b);
 // Sidebar active states
 const sa=(id,on)=>{const e=document.getElementById(id);if(e)e.classList.toggle('active',!!on);};
 sa('sbAuto',b.auto_mode);sa('sbManual',b.manual_mode);
 sa('sbXferOn',b.on_load);sa('sbXferOff','on_load' in b&&!b.on_load);
 const engRun=s.eng_status!=null&&s.eng_status>0;
 sa('sbStart',engRun);sa('sbStop',b.stop_mode&&!engRun);
 // Gauges: prefer gen_va, fallback to first available
 const vavg=(s.gen_va!==null&&s.gen_va!==undefined)?s.gen_va:null;
 G.volt.set(vavg);G.freq.set(s.gen_freq!=null?s.gen_freq:null);
 G.rpm.set(s.rpm!=null?s.rpm:null);G.load.set(s.load_pct!=null?s.load_pct:null);
 // Phase cards
 const ids=[['pv_a','gen_va'],['pv_b','gen_vb'],['pv_c','gen_vc'],['pi_a','ia'],['pi_b','ib'],['pi_c','ic'],['pp_a','pa_kw'],['pp_b','pb_kw'],['pp_c','pc_kw']];
 ids.forEach(([el,k])=>{const e=document.getElementById(el);if(e)e.textContent=f(s[k]);});
 // Auto-hide unused phases (split-phase: A+B=240V, 3-phase: A+B+C)
 const sp=d.single_phase||false;
 const hasC=!sp&&s.gen_vc!=null&&s.gen_vc>0;
 const hide=(id,show)=>{const e=document.getElementById(id);if(e)e.style.display=show?'':'none';};
 hide('phC',hasC);
 const pg=document.querySelector('.phases');if(pg)pg.style.gridTemplateColumns=hasC?'1fr 1fr 1fr':'1fr 1fr';
 hide('llBC',hasC);hide('llCA',hasC);
 // Rename labels for single-phase / split-phase
 if(sp){
  const la=document.getElementById('lblPhA');if(la)la.textContent='L1';
  const lb=document.getElementById('lblPhB');if(lb)lb.textContent='L2';
  const ll=document.getElementById('lblLLAB');if(ll)ll.textContent='L1 \u2013 L2';
 }
 // Line-line + power
 const t=[['v_ab','gen_vab'],['v_bc','gen_vbc'],['v_ca','gen_vca'],['v_tkw','total_kw'],['v_kvar','kvar'],['v_kva','kva'],['v_pf','pf']];
 t.forEach(([el,k])=>{const e=document.getElementById(el);if(e)e.textContent=f(s[k]);});
 // Engine
 const AUTO_STATES=['Standby','Mains OK Delay','Mains Fail Delay','Start Delay','Starting','Warm-up','ATS Close Delay','On Load','Mains Return Delay','Cool Down','ATS Open Delay','ATS Opened','Stop Delay','Stopping'];
 const eng=[['v_bv','batt_v'],['v_cv','charge_v'],['v_rpm2','rpm'],['v_aux','aux1']];
 eng.forEach(([el,k])=>{const e=document.getElementById(el);if(e)e.textContent=f(s[k]);});
 {const e=document.getElementById('v_op');if(e)e.textContent=pressVal(s.oil_press,usePsi?1:0);}
 {const e=document.getElementById('v_es');if(e){const v=s.eng_status;e.textContent=v!=null?(ENG_STATES[Math.floor(v)]||v):'--';}}
 {const e=document.getElementById('v_as');if(e){const v=s.auto_status;e.textContent=v!=null?(AUTO_STATES[Math.floor(v)]||v):'--';}}
 // Water temp with unit conversion
 {const e=document.getElementById('v_wt');if(e)e.textContent=tempVal(s.water_temp,1);}
 pushSpark(s.load_pct);renderSparkline();pushBatt(s.batt_v);
 if(d.mains_ok!=null){const mi=document.getElementById('mainsItem');if(mi)mi.style.display='';const mv=document.getElementById('v_mains');if(mv){mv.textContent=d.mains_ok?'OK':'FAIL';mv.style.color=d.mains_ok?'var(--green)':'var(--red)';}}
 if(d.language)applyI18n(d.language);
 // Runtime
 let hours=s.total_hours!=null?Math.floor(s.total_hours):0;
 let mins=s.total_min!=null?Math.floor(s.total_min):0;
 document.getElementById('rt_hrs').textContent=s.total_hours!=null?hours.toLocaleString()+'h '+String(mins).padStart(2,'0')+'m':'--';
 document.getElementById('rt_starts').textContent=s.total_starts!=null?Math.floor(s.total_starts).toLocaleString():'--';
 document.getElementById('rt_kwh').textContent=s.total_kwh!=null?Math.floor(s.total_kwh).toLocaleString():'--';
 document.getElementById('rt_fw').textContent=s.sw_ver!=null?'v'+f(s.sw_ver,1):'--';
 document.getElementById('rt_hw').textContent=s.hw_ver!=null?'v'+f(s.hw_ver,1):'--';
 // Header sub with controller time
 if(s.ctrl_hour!=null){
  const ts=String(Math.floor(s.ctrl_hour)).padStart(2,'0')+':'+String(Math.floor(s.ctrl_min||0)).padStart(2,'0')+':'+String(Math.floor(s.ctrl_sec||0)).padStart(2,'0');
  document.getElementById('hdrTime').textContent='Controller '+ts;
 }
 // Annunciator — active alarms summary + full grid
 // The common flags only say "something below is lit". Count and list the
 // named alarms; fall back to the common flag when it is lit on its own.
 const COMMON={alarm:1,warning:1,shutdown:1};
 const named=t=>ANN.some(a=>a.t===t&&!COMMON[a.k]&&b[a.k]===true);
 const hasSd=named('sd'),hasW=named('w');
 const sdL=[],wL=[];
 let activeHtml='';
 ANN.forEach(a=>{
  const on=b[a.k]===true;
  // "Common Alarm" lights for warnings and shutdowns alike, so on its own it
  // is reported at warning level; a real shutdown also lights Common Shutdown.
  const dup=a.k==='alarm'?(hasSd||hasW||b.shutdown===true||b.warning===true):(COMMON[a.k]&&(a.t==='sd'?hasSd:hasW));
  const sev=a.k==='alarm'?'w':a.t;
  if(on&&!dup){
   (sev==='sd'?sdL:wL).push(a.l);
   const icon=sev==='sd'
    ?'<svg class="ann-icon" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="10"/><line x1="15" y1="9" x2="9" y2="15"/><line x1="9" y1="9" x2="15" y2="15"/></svg>'
    :'<svg class="ann-icon" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M10.29 3.86L1.82 18a2 2 0 001.71 3h16.94a2 2 0 001.71-3L13.71 3.86a2 2 0 00-3.42 0z"/><line x1="12" y1="9" x2="12" y2="13"/><line x1="12" y1="17" x2="12.01" y2="17"/></svg>';
   activeHtml+=`<div class="ann-active ${sev==='sd'?'sd':'w'}">${icon}<span>${a.l}</span></div>`;
  }
  const lamp=document.getElementById('lmp_'+a.k);
  const row=document.getElementById('ann_'+a.k);
  if(lamp)lamp.className='lamp '+(on?(a.t==='w'?'amber':'red'):'off');
  if(row)row.className='ann'+(on?(a.t==='w'?' active-w':' active-sd'):'');
 });
 const sdCount=sdL.length,wCount=wL.length;
 setStatus(statusOf(live,d,s,b,sdL,wL));
 const summary=document.getElementById('annSummary');
 if(summary){
  if(!live){
   const since=lostAt?' since '+lostAt.toLocaleTimeString([],{hour:'2-digit',minute:'2-digit'}):'';
   const why=d.connected?'Waiting for the first reading.':(d.link_error?d.link_error+'.':'');
   summary.innerHTML='<div class="ann-unk"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"><circle cx="12" cy="12" r="10"/><path d="M9.1 9a3 3 0 015.8 1c0 2-3 2.5-3 4.5"/><line x1="12" y1="17.5" x2="12.01" y2="17.5"/></svg><div>Status unknown: no contact with the controller'+since+'<span>'+esc(why)+' Alarms cannot be shown until it is back.</span></div></div>';
  } else if(sdCount===0&&wCount===0){
   summary.innerHTML='<div class="ann-ok"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M22 11.08V12a10 10 0 1 1-5.93-9.14"/><polyline points="22 4 12 14.01 9 11.01"/></svg>All systems normal — no active alarms</div>';
  } else {
   summary.innerHTML='<div class="ann-active-list">'+activeHtml+'</div>';
  }
 }
 // Header alarm badge
 const ab=document.getElementById('alarmBadge');
 if(!live){ab.textContent='UNKNOWN';ab.className='badge badge-unk';}
 else if(b.estop){ab.textContent='E-STOP';ab.className='badge badge-sd';}
 else if(sdCount>0){ab.textContent=sdCount+' SHUTDOWN';ab.className='badge badge-sd';}
 else if(wCount>0){ab.textContent=wCount+' WARNING';ab.className='badge badge-warn';}
 else{ab.textContent='OK';ab.className='badge badge-ok';}
 // I/O
 IOS.forEach(io=>{
  const on=b[io.k]===true;
  const lamp=document.getElementById('iol_'+io.k);
  const row=document.getElementById('io_'+io.k);
  if(lamp)lamp.className='lamp '+(on?io.c:'off');
  if(row)row.className='io-item '+(on?'on-'+io.c:'off-state');
  const st=row?row.querySelector('.io-state'):null;
  if(st)st.textContent=live?(on?'ON':'OFF'):'--';
 });
 updateIgnition(d.ignition);updateChargers(d.charger);
 // Ambient temperature
 if(d.ambient_temp!=null){
  const ai=document.getElementById('ambItem');if(ai)ai.style.display='';
  const ae=document.getElementById('v_amb');if(ae)ae.textContent=tempVal(d.ambient_temp,1);
  if(d.ambient_temp_name){const al=document.getElementById('lblAmb');if(al)al.textContent=d.ambient_temp_name;}
 }
 // Ambient humidity
 if(d.ambient_humidity!=null){
  const hi=document.getElementById('humItem');if(hi)hi.style.display='';
  const he=document.getElementById('v_hum');if(he)he.textContent=f(d.ambient_humidity,1);
  if(d.ambient_humidity_name){const hl=document.getElementById('lblHum');if(hl)hl.textContent=d.ambient_humidity_name;}
 }
 // Relays
 if(d.relays){
  if(!RELAYS.length)initRelays(d.relays);
  updateRelays(d.relays);
 }

}

/* ── Polling ── */
let fails=0,wasLive=false,lostAt=null;
function esc(t){return String(t).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));}
function poll(){
 fetch('/api/status').then(r=>r.json()).then(d=>{fails=0;update(d);}).catch(()=>{
  // One or two missed polls are noise. After that the readings on screen are
  // stale, so replace them with the same "unknown" state as a lost controller.
  if(++fails===3)update({connected:false,online:false,link_error:'This page cannot reach the monitor',sensors:{},binary:{}});
 });
}

/* ── Commands: confirm, send, report what the machine did ── */
// done(sensors,binary) says when the controller has visibly acted on a command.
const CMDS={
 0:{ids:['sbStart'],name:'Start engine',title:'Start the engine?',msg:'The generator will crank and run.',wait:'Starting: waiting for the engine to run',ok:'Engine is running',late:'Start was accepted, but the engine is not running yet',done:(s,b)=>s.rpm!=null&&s.rpm>100},
 1:{ids:['sbStop'],name:'Stop engine',danger:1,title:'Stop the engine?',msg:'The generator will shut down. If the house is running on it, the house loses that power.',wait:'Stopping: waiting for the engine to stop',ok:'Engine is stopping',late:'Stop was accepted, but the engine is still running',done:(s,b)=>s.rpm!=null&&(s.rpm<=0||s.eng_status>=10)},
 3:{ids:['sbAuto'],name:'Switch to Auto',title:'Switch to Auto?',msg:'The controller will start and stop the generator by itself when mains power fails and returns.',wait:'Switching to Auto',ok:'Now in Auto',late:'Auto was accepted, but the controller has not changed mode',done:(s,b)=>!!b.auto_mode},
 4:{ids:['sbManual'],name:'Switch to Manual',title:'Switch to Manual?',msg:'The generator will no longer start by itself if mains power fails.',wait:'Switching to Manual',ok:'Now in Manual',late:'Manual was accepted, but the controller has not changed mode',done:(s,b)=>!!b.manual_mode},
 6:{ids:['sbXferOn'],name:'Transfer to generator',title:'Transfer the load to the generator?',msg:'The house will be supplied by the generator.',wait:'Transferring to the generator',ok:'Load is on the generator',late:'Transfer was accepted, but the switch has not closed',done:(s,b)=>!!b.on_load},
 5:{ids:['sbXferOff'],name:'Transfer to mains',danger:1,title:'Transfer the load to mains?',msg:'The house will be supplied by mains. If mains is down, the house loses power.',wait:'Transferring to mains',ok:'Load is off the generator',late:'Transfer was accepted, but the switch has not opened',done:(s,b)=>'on_load' in b&&!b.on_load},
 7:{ids:['sbReset'],name:'Reset faults',title:'Reset faults?',msg:'Clears the controller\'s active alarms. A fault that is still present will come back.',ok:'Fault reset accepted'}
};
let pending=null,ctlLive=false,modalRun=null,modalOpener=null;
function setControlsLive(live){
 ctlLive=live;
 const off=!live||!!pending;
 document.querySelectorAll('.sb-btn,.fab-item-btn').forEach(e=>{e.disabled=off;});
 const rb=document.getElementById('exRunBtn');if(rb)rb.disabled=off;
 const n=document.getElementById('sbNote');if(n)n.hidden=live;
 let fn=document.getElementById('fabNote');
 if(!fn){const m=document.querySelector('.fab-menu');if(m){fn=document.createElement('p');fn.id='fabNote';fn.className='ctl-note';fn.textContent='Controls are off until the controller is back';m.appendChild(fn);}}
 if(fn)fn.hidden=live;
}
function setBusy(c,on){Object.keys(CMDS).forEach(k=>CMDS[k].ids.forEach(id=>{const e=document.getElementById(id);if(e)e.classList.toggle('busy',on&&CMDS[k]===c);}));}
function trackPending(live,s,b){
 if(!pending)return;
 const c=pending.c;
 if(!live){endPending('Lost contact with the controller before "'+c.name+'" could be confirmed','err');return;}
 // Only judge readings polled after the controller accepted the command.
 if(!pending.accepted)return;
 if(c.done(s,b)){endPending(c.ok,'ok');return;}
 if(Date.now()>pending.until)endPending(c.late,'err');
}
function endPending(msg,cls){setBusy(pending.c,false);pending=null;setControlsLive(ctlLive);toast(msg,cls,cls==='ok'?3000:7000);}
function cmd(coil){
 const c=CMDS[coil];if(!c||!ctlLive||pending)return;
 askConfirm({title:c.title,msg:c.msg,ok:c.name,danger:c.danger,pin:true,run:()=>sendCmd(coil)});
}
function sendCmd(coil){
 const c=CMDS[coil];
 pending={c:c,accepted:false,until:Date.now()+30000};
 setBusy(c,true);setControlsLive(ctlLive);
 toast(c.name+': sending','wait',0);
 fetch('/api/command',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({coil:coil})})
 .then(r=>r.json()).then(d=>{
  if(!d.ok){endPending(c.name+' failed: '+(d.error||'the controller did not accept it'),'err');return;}
  if(!c.done){endPending(c.ok,'ok');setTimeout(poll,500);return;}
  // Accepted. Hold the pending state until a later poll shows the result.
  toast(c.wait,'wait',0);
  setTimeout(()=>{if(pending&&pending.c===c)pending.accepted=true;poll();},700);
 })
 .catch(()=>endPending(c.name+' failed: this page cannot reach the monitor','err'));
}
/* One confirmation dialog for every action that changes something. */
function askConfirm(o){
 if(o.pin&&requirePin(function(){askConfirm(o);}))return;
 modalRun=o.run;modalOpener=document.activeElement;
 document.getElementById('modalTitle').textContent=o.title;
 document.getElementById('modalMsg').textContent=o.msg;
 const ok=document.getElementById('modalOk');
 ok.className=o.danger?'m-danger':'m-confirm';
 ok.textContent=o.ok;
 const pr=document.getElementById('modalPinRow'),pi=document.getElementById('modalPin');
 pr.hidden=!o.secret;pi.value='';
 document.getElementById('confirmModal').classList.add('show');
 if(o.secret)pi.focus();else document.getElementById('modalCancel').focus();
}
function closeModal(){
 document.getElementById('confirmModal').classList.remove('show');modalRun=null;
 if(modalOpener&&modalOpener.focus&&document.contains(modalOpener))modalOpener.focus();
 modalOpener=null;
}
function modalConfirm(){
 const pr=document.getElementById('modalPinRow'),pi=document.getElementById('modalPin'),secret=pr.hidden?null:pi.value.trim();
 if(secret!==null&&!/^[0-9]{4,8}$/.test(secret)){pi.focus();return;}
 const run=modalRun;closeModal();pi.value='';if(run)run(secret);
}
document.getElementById('confirmModal').addEventListener('mousedown',function(e){if(e.target===this)closeModal();});
// Escape closes the open dialog; Tab stays inside it; Enter submits the PIN.
document.addEventListener('keydown',function(e){
 const pin=document.getElementById('pinOverlay'),cm=document.getElementById('confirmModal');
 const box=pin.classList.contains('show')?pin:(cm.classList.contains('show')?cm:null);
 if(!box){if(e.key==='Escape')closeFab();return;}
 if(e.key==='Escape'){e.preventDefault();if(box===pin)closePinModal();else closeModal();return;}
 if(e.key==='Enter'&&box===pin&&e.target.tagName==='INPUT'){e.preventDefault();pinOk();return;}
 if(e.key==='Enter'&&box===cm&&e.target.id==='modalPin'){e.preventDefault();modalConfirm();return;}
 if(e.key!=='Tab')return;
 const f=box.querySelectorAll('button,input');if(!f.length)return;
 const first=f[0],last=f[f.length-1];
 if(!box.contains(document.activeElement)){e.preventDefault();first.focus();}
 else if(e.shiftKey&&document.activeElement===first){e.preventDefault();last.focus();}
 else if(!e.shiftKey&&document.activeElement===last){e.preventDefault();first.focus();}
});
let toastTimer=null;
function toast(msg,cls,ms){
 const t=document.getElementById('toast');t.textContent=msg;t.className='toast show '+(cls||'');
 clearTimeout(toastTimer);
 if(ms!==0)toastTimer=setTimeout(()=>t.classList.remove('show'),ms||(cls==='err'?6000:3000));
}

/* ── Relay toggle ── */
let RELAYS=[];
function initRelays(rels){
 if(!rels||!rels.length)return;
 RELAYS=rels;
 const sec=document.getElementById('relaySection');
 if(sec)sec.style.display='';
 let h='';
 rels.forEach(r=>{
  const i=r.idx;
  h+=`<div class="relay-item" id="rly_${i}"><span class="relay-lbl">${r.name}</span><label class="toggle"><input type="checkbox" id="rly_cb_${i}" onchange="toggleRelay(${i},this.checked)"><span class="slider"></span></label><span class="relay-state" id="rly_st_${i}">OFF</span></div>`;
 });
 document.getElementById('relayPanel').innerHTML=h;
}
function updateRelays(rels){
 if(!rels||!rels.length)return;
 rels.forEach(r=>{
  const i=r.idx;
  const on=!!r.state;
  const row=document.getElementById('rly_'+i);
  const cb=document.getElementById('rly_cb_'+i);
  const st=document.getElementById('rly_st_'+i);
  if(row)row.className='relay-item'+(on?' relay-on':'');
  if(cb&&cb.checked!==on)cb.checked=on;
  if(st)st.textContent=on?'ON':'OFF';
 });
}
function toggleRelay(idx,on){
 if(requirePin(function(){var c=document.getElementById('rly_cb_'+idx);if(c)c.checked=on;toggleRelay(idx,on);})){var c=document.getElementById('rly_cb_'+idx);if(c)c.checked=!on;return;}
 fetch('/api/relay',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({relay:idx,state:on})})
 .then(r=>r.json()).then(d=>{
  if(!d.ok)toast('Relay command failed','err');
  setTimeout(poll,300);
 }).catch(()=>toast('Communication error','err'));
}

/* ── Exercise Schedule ── */
let exLoaded=false;
function loadExercise(){
 fetch('/api/exercise').then(r=>r.json()).then(d=>{
  document.getElementById('exEnabled').checked=d.enabled;
  document.getElementById('exEnabledLbl').textContent=d.enabled?'Enabled':'Disabled';
  document.getElementById('exDay').value=d.day;
  document.getElementById('exHour').value=d.hour;
  document.getElementById('exMinute').value=d.minute;
  document.getElementById('exDuration').value=d.duration;
  document.getElementById('exXfer').checked=!!d.load_transfer;
  updateExStatus(d);
  exLoaded=true;
 }).catch(()=>{});
}
function updateExStatus(d){
 const stEl=document.getElementById('exState');
 const failed=d.state==='failed';
 const active=d.state&&d.state!=='idle'&&!failed;
 if(failed){
  let txt='FAILED';
  if(d.fail_reason)txt+=': '+d.fail_reason;
  stEl.textContent=txt;
  stEl.style.color='var(--red)';
  document.getElementById('exRunBtn').style.display='';
  document.getElementById('exStopBtn').style.display='none';
 } else if(active){
  const lost=d.state==='comms_lost';
  let txt=lost?'Communication lost - will stop the engine when the controller is back':d.state.charAt(0).toUpperCase()+d.state.slice(1);
  if(d.remaining>0)txt+=' ('+Math.floor(d.remaining/60)+'m '+String(d.remaining%60).padStart(2,'0')+'s remaining)';
  stEl.textContent=txt;
  stEl.style.color=lost?'var(--red)':'var(--green)';
  document.getElementById('exRunBtn').style.display='none';
  document.getElementById('exStopBtn').style.display='';
 } else {
  stEl.textContent='Idle';
  stEl.style.color='var(--dim)';
  document.getElementById('exRunBtn').style.display='';
  document.getElementById('exStopBtn').style.display='none';
 }
 document.getElementById('exLastRun').textContent=d.last_run||'Never';
 updateExCountdown(d);
}
function pollExercise(){
 if(!exLoaded)return;
 fetch('/api/exercise').then(r=>r.json()).then(d=>updateExStatus(d)).catch(()=>{});
}
function saveExercise(){
 const cfg={
  enabled:document.getElementById('exEnabled').checked,
  day:parseInt(document.getElementById('exDay').value),
  hour:parseInt(document.getElementById('exHour').value),
  minute:parseInt(document.getElementById('exMinute').value),
  duration:parseInt(document.getElementById('exDuration').value),
  load_transfer:document.getElementById('exXfer').checked
 };
 fetch('/api/exercise',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(cfg)})
 .then(r=>r.json()).then(d=>{toast(d.ok?'Exercise config saved':'Save failed',d.ok?'ok':'err');loadExercise();})
 .catch(()=>toast('Communication error','err'));
}
function runExercise(){
 if(!ctlLive)return;
 const mins=parseInt(document.getElementById('exDuration').value)||0;
 const xfer=document.getElementById('exXfer').checked;
 askConfirm({title:'Run the exercise now?',msg:'The engine will start, run for '+mins+' minutes, then stop and return to Auto.'+(xfer?' The load will be transferred to the generator during the run.':''),ok:'Start exercise',pin:true,run:doRunExercise});
}
function doRunExercise(){
 fetch('/api/exercise',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({action:'start'})})
 .then(r=>r.json()).then(d=>{toast(d.ok?'Exercise started':'Exercise not started: '+(d.error||'the monitor refused'),d.ok?'ok':'err');loadExercise();})
 .catch(()=>toast('Communication error','err'));
}
function stopExercise(){
 fetch('/api/exercise',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({action:'stop'})})
 .then(r=>r.json()).then(d=>{toast(d.ok?'Exercise stopped':(d.error||'Exercise could not be stopped'),d.ok?'ok':'err');loadExercise();})
 .catch(()=>toast('Communication error','err'));
}
document.getElementById('exEnabled').addEventListener('change',function(){
 document.getElementById('exEnabledLbl').textContent=this.checked?'Enabled':'Disabled';
});

/* ── Section switching ── */
function switchSec(id){
 document.querySelectorAll('.section').forEach(s=>s.classList.remove('active'));
 document.querySelectorAll('.nav-tab').forEach(t=>t.classList.remove('active'));
 const sec=document.getElementById('sec-'+id);
 if(sec)sec.classList.add('active');
 const tab=document.querySelector('.nav-tab[data-sec=\"'+id+'\"]');
 if(tab)tab.classList.add('active');
 if(id==='history'){if(rtDays)renderRuntimeChart(rtDays);renderBattSparkline();}
}

/* ── Relay Thermostat ── */
let thData=null;
let thSensors=[];
function loadThermostat(){
 fetch('/api/thermostat').then(r=>r.json()).then(d=>{
  thData=d.relays||[];
  thSensors=d.sensors||[];
  if(thData.length>0)document.getElementById('thermostatSection').style.display='';
  renderThermostat();
 }).catch(()=>{});
}
function renderThermostat(){
 const p=document.getElementById('thermostatPanel');
 if(!p||!thData)return;
 let h='';
 thData.forEach(r=>{
  const active=r.enabled?'th-active':'';
  const rdCls=r.relay_on?'th-on':'th-off';
  const rdTxt=r.reading!=null?tempVal(r.reading,1)+tempUnit():'--';
  const relSt=r.relay_on?'ON':'OFF';
  h+='<div class="th-relay '+active+'" data-idx="'+r.idx+'">';
  h+='<div class="th-hdr"><span class="th-name"><label class="toggle"><input type="checkbox" class="th-en" data-idx="'+r.idx+'"'+(r.enabled?' checked':'')+' onchange="thToggle(this)"><span class="slider"></span></label><span>'+r.name+'</span></span>';
  h+='<span class="th-reading '+rdCls+'">'+rdTxt+' ('+relSt+')</span></div>';
  h+='<div class="th-fields">';
  h+='<div class="th-field"><label>Sensor</label><select class="th-sensor" data-idx="'+r.idx+'">';
  h+='<option value="">-- None --</option>';
  thSensors.forEach(s=>{
   h+='<option value="'+s.key+'"'+(r.sensor===s.key?' selected':'')+'>'+s.label+'</option>';
  });
  h+='</select></div>';
  var onDisp=useFahr?cToF(r.on_below):r.on_below;
  var offDisp=useFahr?cToF(r.off_above):r.off_above;
  h+='<div class="th-field"><label>ON Below ('+tempUnit()+')</label><input type="number" class="th-on" data-idx="'+r.idx+'" step="0.5" value="'+onDisp.toFixed(1)+'"></div>';
  h+='<div class="th-field"><label>OFF Above ('+tempUnit()+')</label><input type="number" class="th-off" data-idx="'+r.idx+'" step="0.5" value="'+offDisp.toFixed(1)+'"></div>';
  h+='</div></div>';
 });
 p.innerHTML=h;
}
function thToggle(el){
 const idx=parseInt(el.dataset.idx);
 const item=thData.find(r=>r.idx===idx);
 if(item)item.enabled=el.checked;
 const card=el.closest('.th-relay');
 if(card){if(el.checked)card.classList.add('th-active');else card.classList.remove('th-active');}
}
function pollThermostat(){
 if(!thData||thData.length===0)return;
 fetch('/api/thermostat').then(r=>r.json()).then(d=>{
  const fresh=d.relays||[];
  fresh.forEach(f=>{
   const old=thData.find(r=>r.idx===f.idx);
   if(old){old.reading=f.reading;old.relay_on=f.relay_on;}
  });
  // Update readings only
  thData.forEach(r=>{
   const card=document.querySelector('.th-relay[data-idx="'+r.idx+'"]');
   if(!card)return;
   const rd=card.querySelector('.th-reading');
   if(rd){
    rd.textContent=(r.reading!=null?tempVal(r.reading,1)+tempUnit():'--')+' ('+(r.relay_on?'ON':'OFF')+')';
    rd.className='th-reading '+(r.relay_on?'th-on':'th-off');
   }
  });
 }).catch(()=>{});
}
function saveThermostat(){
 const cfg=thData.map(r=>{
  const el_en=document.querySelector('.th-en[data-idx="'+r.idx+'"]');
  const el_s=document.querySelector('.th-sensor[data-idx="'+r.idx+'"]');
  const el_on=document.querySelector('.th-on[data-idx="'+r.idx+'"]');
  const el_off=document.querySelector('.th-off[data-idx="'+r.idx+'"]');
  return {
   idx:r.idx,
   enabled:el_en?el_en.checked:false,
   sensor:el_s?el_s.value:'',
   on_below:useFahr?(((el_on?parseFloat(el_on.value):5.0)-32)*5/9):(el_on?parseFloat(el_on.value):5.0),
   off_above:useFahr?(((el_off?parseFloat(el_off.value):10.0)-32)*5/9):(el_off?parseFloat(el_off.value):10.0)
  };
 });
 fetch('/api/thermostat',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(cfg)})
 .then(r=>r.json()).then(d=>{toast(d.ok?'Thermostat config saved':'Save failed',d.ok?'ok':'err');loadThermostat();})
 .catch(()=>toast('Communication error','err'));
}

/* ── Event Log ── */
function loadEventLog(){
 fetch('/api/eventlog').then(r=>r.json()).then(d=>{
  const wrap=document.getElementById('evtlogWrap');
  const empty=document.getElementById('evtEmpty');
  const cnt=document.getElementById('evtCount');
  if(!d.events||d.events.length===0){
   wrap.innerHTML='<div class="evtlog-empty">No events recorded</div>';
   cnt.textContent='';
   return;
  }
  cnt.textContent=d.events.length+' event'+(d.events.length!==1?'s':'');
  let html='<table class="evtlog-tbl"><thead><tr><th>Time</th><th>Event</th></tr></thead><tbody>';
  d.events.forEach(e=>{
   html+='<tr><td class="evt-ts">'+e.time+'</td><td class="evt-msg">'+e.msg.replace(/</g,'&lt;')+'</td></tr>';
  });
  html+='</tbody></table>';
  wrap.innerHTML=html;
 }).catch(()=>{});
}
function clearEventLog(){
 askConfirm({title:'Clear the event log?',msg:'All entries are deleted. This cannot be undone.',ok:'Clear log',danger:1,run:doClearEventLog});
}
function doClearEventLog(){
 fetch('/api/eventlog',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({action:'clear'})})
 .then(r=>r.json()).then(d=>{toast(d.ok?'Event log cleared':'Clear failed',d.ok?'ok':'err');loadEventLog();})
 .catch(()=>toast('Communication error','err'));
}

/* ── PIN Lock ── */
var pinCode=typeof cfgPin!=='undefined'?cfgPin:'',pinEnabled=pinCode.length===4,pinVerified=false,pendingCmdAfterPin=null;
function requirePin(cb){if(!pinEnabled||pinVerified)return false;pendingCmdAfterPin=cb;document.getElementById('pinTitle').textContent='Enter PIN';document.getElementById('pinSub').textContent='PIN required for this action';document.getElementById('pinOkBtn').textContent='Unlock';clearPinInputs();document.getElementById('pinMsg').textContent='';pinOpener=pinOpener||document.activeElement;document.getElementById('pinOverlay').classList.add('show');setTimeout(function(){document.getElementById('pin0').focus();},100);return true;}
function updateLockBtn(){var b=document.getElementById('lockBtn');if(!b)return;if(!pinEnabled){b.style.display='none';return;}b.innerHTML=pinVerified?'<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><rect x="3" y="11" width="18" height="11" rx="2"/><path d="M7 11V7a5 5 0 0119 0"/></svg>':'<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><rect x="3" y="11" width="18" height="11" rx="2"/><path d="M7 11V7a5 5 0 0110 0v4"/></svg>';b.title=pinVerified?'Controls unlocked (click to re-lock)':'PIN lock active';}
function openPinModal(){if(!pinEnabled)return;if(pinVerified){pinVerified=false;updateLockBtn();toast('Controls locked','ok');return;}document.getElementById('pinTitle').textContent='Unlock';document.getElementById('pinSub').textContent='Enter PIN to unlock controls';document.getElementById('pinOkBtn').textContent='Unlock';clearPinInputs();document.getElementById('pinMsg').textContent='';pinOpener=pinOpener||document.activeElement;document.getElementById('pinOverlay').classList.add('show');setTimeout(function(){document.getElementById('pin0').focus();},100);}
var pinOpener=null;
function closePinModal(){document.getElementById('pinOverlay').classList.remove('show');if(pinOpener&&pinOpener.focus&&document.contains(pinOpener))pinOpener.focus();pinOpener=null;}
function clearPinInputs(){for(var i=0;i<4;i++)document.getElementById('pin'+i).value='';}
function getPinVal(){var v='';for(var i=0;i<4;i++)v+=document.getElementById('pin'+i).value;return v;}
function pinAdv(el,nx){el.value=el.value.replace(/[^0-9]/g,'').slice(-1);if(el.value&&nx!=null)document.getElementById('pin'+nx).focus();}
function pinBk(ev,i){if(ev.key==='Backspace'&&!ev.target.value&&i>0){document.getElementById('pin'+(i-1)).focus();}}
function pinOk(){var v=getPinVal();if(v.length!==4){document.getElementById('pinMsg').textContent='Enter all 4 digits';return;}if(v===pinCode){pinVerified=true;updateLockBtn();closePinModal();toast('Controls unlocked','ok');if(pendingCmdAfterPin){pendingCmdAfterPin();pendingCmdAfterPin=null;}}else{document.getElementById('pinMsg').textContent='Wrong PIN';clearPinInputs();document.getElementById('pin0').focus();}}
updateLockBtn();



/* ── FAB toggle ── */
function toggleFab(){
 var w=document.getElementById('fabWrap');
 var b=document.getElementById('fabToggle');
 w.classList.toggle('open');
 b.classList.toggle('open');
 b.setAttribute('aria-expanded',w.classList.contains('open'));
}
function closeFab(){
 var w=document.getElementById('fabWrap');
 var b=document.getElementById('fabToggle');
 w.classList.remove('open');
 b.classList.remove('open');
 b.setAttribute('aria-expanded','false');
}
// Close FAB when tapping outside
document.addEventListener('click',function(e){
 var w=document.getElementById('fabWrap');
 if(w&&w.classList.contains('open')&&!w.contains(e.target))closeFab();
});

/* ── Init ── */
initGauges();initPanels();updateTempUnits();updatePressUnits();poll();setInterval(poll,2500);
loadExercise();setInterval(pollExercise,3000);
loadThermostat();setInterval(pollThermostat,5000);
loadEventLog();setInterval(loadEventLog,10000);
loadMaint();setInterval(loadMaint,30000);
loadFuel();setInterval(loadFuel,15000);
loadRuntimeHistory();
loadBattHistory();
/* silently fetch config at startup to relabel I/O names */
fetch('/api/config').then(r=>r.json()).then(d=>{if(d&&d.ok){cfgData=d;renderCfg(d);relabelIO(d);var st=document.getElementById('cfgStatus');if(st){st.textContent='OK';st.className='cfg-status ok';}}}).catch(()=>{});

function toggleAnnFull(){
 const f=document.getElementById('annFull');
 const t=document.getElementById('annToggle');
 f.classList.toggle('show');
 t.classList.toggle('open');
 t.querySelector('svg').nextSibling.textContent=f.classList.contains('show')?' Hide indicators':' Show all indicators';
}

/* ── CSV Export ── */
function exportCSV(){fetch('/api/eventlog').then(r=>r.json()).then(d=>{
 if(!d.events||!d.events.length){toast('No events to export','err');return;}
 let csv='Timestamp,Event\n';d.events.forEach(e=>{csv+='"'+e.time+'","'+e.msg.replace(/"/g,'""')+'"\n';});
 const b=new Blob([csv],{type:'text/csv'});const a=document.createElement('a');a.href=URL.createObjectURL(b);
 a.download='genset_events_'+new Date().toISOString().slice(0,10)+'.csv';a.click();URL.revokeObjectURL(a.href);toast('CSV exported','ok');
}).catch(()=>toast('Export failed','err'));}

/* ── Next Exercise Countdown ── */
function updateExCountdown(d){
 const el=document.getElementById('exNext');if(!el)return;
 if(!d||!d.enabled||d.state!=='idle'){el.textContent='--';return;}
 const now=new Date();let next=new Date();next.setHours(d.hour,d.minute,0,0);
 if(d.day<7){let diff=d.day-now.getDay();if(diff<0||(diff===0&&now>=next))diff+=7;next.setDate(now.getDate()+diff);}else{if(now>=next)next.setDate(next.getDate()+1);}
 const ms=next-now;if(ms<=0){el.textContent='Imminent';return;}
 const h=Math.floor(ms/3600000),m=Math.floor((ms%3600000)/60000);
 el.textContent=h>=24?Math.floor(h/24)+'d '+(h%24)+'h':h+'h '+m+'m';
}

/* ── Load History Sparkline ── */
const sparkBuf=[];
function pushSpark(v){sparkBuf.push(v!=null?v:0);if(sparkBuf.length>120)sparkBuf.shift();}
function renderSparkline(){const w=document.getElementById('loadSparkWrap');if(!w||sparkBuf.length<3)return;
 const W=w.clientWidth||160,H=32,mx=Math.max(...sparkBuf,1);
 const pts=sparkBuf.map((v,i)=>((i/(sparkBuf.length-1))*W).toFixed(1)+','+(H-v/mx*H).toFixed(1)).join(' ');
 w.innerHTML='<svg class="sparkline" viewBox="0 0 '+W+' '+H+'" preserveAspectRatio="none"><polygon class="spark-area" points="0,'+H+' '+pts+' '+W+','+H+'" fill="var(--green)"/><polyline class="spark-line" points="'+pts+'" stroke="var(--green)"/></svg>';
}

/* ── Battery Voltage Trend ── */
let bMin=999,bMax=0,bSum=0,bCnt=0;
const battBuf=[];
function pushBatt(v){if(v==null||v<=0)return;
 battBuf.push(v);if(battBuf.length>240)battBuf.shift();
 const mn=document.getElementById('battMin'),mx=document.getElementById('battMax'),av=document.getElementById('battAvg'),nw=document.getElementById('battNow');
 if(nw)nw.textContent=v.toFixed(1)+'V';
 if(bCnt>0){if(mn)mn.textContent=bMin.toFixed(1)+'V';if(mx)mx.textContent=bMax.toFixed(1)+'V';if(av)av.textContent=(bSum/bCnt).toFixed(1)+'V';}
 renderBattSparkline();
}
function loadBattHistory(){fetch('/api/battery_history').then(r=>r.json()).then(d=>{
 if(d.samples&&d.samples.length){d.samples.forEach(v=>battBuf.push(v));}
 if(d.count>0){bMin=d.min;bMax=d.max;bSum=d.avg*d.count;bCnt=d.count;
  const mn=document.getElementById('battMin'),mx=document.getElementById('battMax'),av=document.getElementById('battAvg');
  if(mn)mn.textContent=bMin.toFixed(1)+'V';if(mx)mx.textContent=bMax.toFixed(1)+'V';if(av)av.textContent=(bSum/bCnt).toFixed(1)+'V';
 }
 if(battBuf.length>0){const nw=document.getElementById('battNow');if(nw)nw.textContent=battBuf[battBuf.length-1].toFixed(1)+'V';}
 renderBattSparkline();
}).catch(()=>{});}
function renderBattSparkline(){const w=document.getElementById('battSparkWrap');if(!w||battBuf.length<3)return;
 const W=w.clientWidth||200,H=48;
 const lo=Math.min(...battBuf),hi=Math.max(...battBuf);
 const range=hi-lo||1;const pad=range*0.1;
 const yMin=lo-pad,yMax=hi+pad,yR=yMax-yMin;
 const pts=battBuf.map((v,i)=>((i/(battBuf.length-1))*W).toFixed(1)+','+(H-(v-yMin)/yR*H).toFixed(1)).join(' ');
 w.innerHTML='<svg viewBox="0 0 '+W+' '+H+'" preserveAspectRatio="none"><polygon points="0,'+H+' '+pts+' '+W+','+H+'" fill="var(--cyan)" opacity=".12"/><polyline points="'+pts+'" fill="none" stroke="var(--cyan)" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round"/></svg>';
}

/* ── Maintenance Tracker ── */
function loadMaint(){fetch('/api/maintenance').then(r=>r.json()).then(d=>{
 const s=document.getElementById('maintSection');
 if(!d.items||!d.items.length){if(s)s.style.display='none';return;}
 if(s)s.style.display='';renderMaint(d.items,d.total_hours||0);
}).catch(()=>{});}
function renderMaint(items,hrs){const el=document.getElementById('maintList');if(!el)return;let h='';
 items.forEach((m,i)=>{const used=hrs-m.reset;const rem=m.interval-used;
  const cls=rem<=0?'maint-overdue':rem<m.interval*0.1?'maint-due':'';
  const rc=rem<=0?'overdue':rem<m.interval*0.1?'due':'ok';
  h+='<div class="maint-item '+cls+'"><div><div class="maint-name">'+m.name+'</div>';
  h+='<div class="maint-edit-row"><span class="maint-info" id="maintIv'+i+'">Every '+m.interval+'h</span>';
  h+=' <button class="maint-edit-btn" title="Edit interval" onclick="editMaintInterval('+i+','+m.interval+')">\u270E</button></div>';
  h+='<div class="maint-info">'+Math.round(used)+'h since service</div></div>';
  h+='<div style="text-align:right"><div class="maint-remaining '+rc+'">'+(rem>0?Math.round(rem)+'h left':'OVERDUE '+Math.abs(Math.round(rem))+'h')+'</div>';
  h+='<button class="evtlog-clear" style="margin-top:4px" onclick="resetMaint('+i+')">Reset</button></div></div>';
 });el.innerHTML=h;}
function editMaintInterval(i,cur){const sp=document.getElementById('maintIv'+i);if(!sp)return;
 sp.innerHTML='<input type="number" min="1" max="9999" value="'+cur+'" id="maintIvIn'+i+'" onkeydown="if(event.key===\'Enter\')saveMaintInterval('+i+')">';
 sp.innerHTML+=' <button class="maint-edit-btn" onclick="saveMaintInterval('+i+')">\u2714</button>';}
function saveMaintInterval(i){const inp=document.getElementById('maintIvIn'+i);if(!inp)return;
 const v=parseInt(inp.value);if(!v||v<1){toast('Invalid interval','err');return;}
 fetch('/api/maintenance',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({action:'update',index:i,interval:v})})
 .then(r=>r.json()).then(d=>{toast(d.ok?'Interval updated':'Failed',d.ok?'ok':'err');loadMaint();}).catch(()=>toast('Error','err'));}
function resetMaint(i){askConfirm({title:'Reset this service interval?',msg:'Records the service as done at the current engine hours.',ok:'Reset interval',run:()=>doResetMaint(i)});}
function doResetMaint(i){fetch('/api/maintenance',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({action:'reset',index:i})})
 .then(r=>r.json()).then(d=>{toast(d.ok?'Service interval reset':'Not reset: '+(d.error||'the monitor refused'),d.ok?'ok':'err');loadMaint();}).catch(()=>toast('Not reset: this page cannot reach the monitor','err'));}

/* ── Config Export / Import (all settings) ── */
async function exportAllConfig(){
 try{
  const [ex,th,mt,fu]=await Promise.all([
   fetch('/api/exercise').then(r=>r.json()),
   fetch('/api/thermostat').then(r=>r.json()),
   fetch('/api/maintenance').then(r=>r.json()),
   fetch('/api/fuel').then(r=>r.json())
  ]);
  const cfg={version:1,exported:new Date().toISOString(),
   exercise:{enabled:ex.enabled,day:ex.day,hour:ex.hour,minute:ex.minute,duration:ex.duration,load_transfer:ex.load_transfer},
   thermostat:(th.relays||[]).map(r=>({idx:r.idx,name:r.name,enabled:r.enabled,sensor:r.sensor,on_below:r.on_below,off_above:r.off_above})),
   maintenance:{items:mt.items||[],total_hours:mt.total_hours||0},
   fuel:{tank_size:fu.tank_size||0,rate_idle:fu.rate_idle||0,rate_full:fu.rate_full||0}
  };
  const blob=new Blob([JSON.stringify(cfg,null,2)],{type:'application/json'});
  const a=document.createElement('a');a.href=URL.createObjectURL(blob);a.download='genset_config_'+new Date().toISOString().slice(0,10)+'.json';a.click();URL.revokeObjectURL(a.href);
  toast('Config exported','ok');
 }catch(e){toast('Export failed','err');}
}
async function importAllConfig(ev){const file=ev.target.files[0];if(!file)return;
 const reader=new FileReader();reader.onload=async function(e){try{
  const cfg=JSON.parse(e.target.result);
  if(!cfg.version){toast('Invalid config file','err');return;}
  let ok=0,fail=0;
  // Exercise
  if(cfg.exercise){try{const r=await fetch('/api/exercise',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(cfg.exercise)});const d=await r.json();if(d.ok)ok++;else fail++;}catch(x){fail++;}}
  // Thermostat
  if(cfg.thermostat&&cfg.thermostat.length){try{const r=await fetch('/api/thermostat',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(cfg.thermostat)});const d=await r.json();if(d.ok)ok++;else fail++;}catch(x){fail++;}}
  // Maintenance
  if(cfg.maintenance&&cfg.maintenance.items){try{const r=await fetch('/api/maintenance',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({action:'import',items:cfg.maintenance.items})});const d=await r.json();if(d.ok)ok++;else fail++;}catch(x){fail++;}}
  toast(ok+' config(s) imported'+(fail?' ('+fail+' failed)':''),fail?'err':'ok');
  loadExercise();loadThermostat();loadMaint();loadFuel();
 }catch(x){toast('Invalid JSON file','err');}};reader.readAsText(file);ev.target.value='';}

/* ── Fuel Level ── */
const FUEL_NAMES={diesel:'Diesel',propane:'Propane',natural_gas:'Natural Gas',gasoline:'Gasoline'};
function loadFuel(){fetch('/api/fuel').then(r=>r.json()).then(d=>{
 const s=document.getElementById('fuelSection');
 if(!d.tank_size&&!d.sensor){if(s)s.style.display='none';return;}
 if(s)s.style.display='';renderFuel(d);
}).catch(()=>{});}
function renderFuel(d){
 const isSensor=!!d.sensor;
 const fname=FUEL_NAMES[d.fuel_type]||d.fuel_type||'Fuel';
 const vu=d.vol_unit||'L';
 const ru=d.rate_unit||'lph';
 const title=document.getElementById('fuelTitle');
 if(title)title.textContent=fname+(isSensor?' Level':' Estimate');
 const pct=Math.max(0,Math.min(100,d.pct||0));
 const bar=document.getElementById('fuelBar');
 if(bar){bar.style.width=pct+'%';bar.style.background=pct>25?'var(--green)':pct>10?'var(--orange)':'var(--red)';}
 const t=document.getElementById('fuelPct');if(t)t.textContent=d.waiting?'Waiting...':Math.round(pct)+'%';
 const rs=document.getElementById('fuelRemainStat');if(rs)rs.style.display=(d.tank_size>0)?'':'none';
 const r=document.getElementById('fuelRemain');if(r)r.textContent=(d.remain||0).toFixed(1);
 const rvu=document.getElementById('fuelVolUnit');if(rvu)rvu.textContent=vu;
 const hasRate=(d.eff_rate>0||d.rate_idle>0||d.rate_full>0);
 const rateStat=document.getElementById('fuelRateStat');
 if(rateStat){rateStat.style.display=hasRate?'':'none';}
 const rateEl=document.getElementById('fuelRate');
 if(rateEl&&hasRate)rateEl.textContent=(d.eff_rate||0).toFixed(1);
 const rateU=document.getElementById('fuelRateUnit');if(rateU)rateU.textContent=ru;
 const rts=document.getElementById('fuelRuntimeStat');if(rts)rts.style.display=(hasRate&&d.remain>0)?'':'none';
 const rt=document.getElementById('fuelRuntime');if(rt)rt.textContent=(d.est_hours||0).toFixed(1);
 const tks=document.getElementById('fuelTankStat');if(tks)tks.style.display=(d.tank_size>0)?'':'none';
 const tk=document.getElementById('fuelTank');if(tk)tk.textContent=(d.tank_size||0).toFixed(0);
 const tku=document.getElementById('fuelTankUnit');if(tku)tku.textContent=vu;
 const fb=document.getElementById('fuelFillBtn');if(fb)fb.style.display=isSensor?'none':'';
}
function fillTank(){askConfirm({title:'Mark the tank as filled?',msg:'Resets the fuel estimate to a full tank.',ok:'Mark filled',run:doFillTank});}
function doFillTank(){fetch('/api/fuel',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({action:'fill'})})
 .then(r=>r.json()).then(d=>{toast(d.ok?'Tank marked filled':'Not marked: '+(d.error||'the monitor refused'),d.ok?'ok':'err');loadFuel();}).catch(()=>toast('Not marked: this page cannot reach the monitor','err'));}

/* ── Runtime History Chart ── */
let rtDays=null;
function loadRuntimeHistory(){fetch('/api/runtime_history').then(r=>r.json()).then(d=>{
 if(d.days&&d.days.length){rtDays=d.days;renderRuntimeChart(d.days);}}).catch(()=>{});}
function renderRuntimeChart(days){
 const svg=document.getElementById('runtimeChart');if(!svg||!days.length)return;
 const W=svg.clientWidth||600,H=140,pt=20,pb=20,pl=35,pr=10;
 const cW=W-pl-pr,cH=H-pt-pb,maxH=Math.max(...days.map(d=>d.h),0.1);
 const bwMax=40,bw=Math.min(bwMax,Math.max(6,Math.floor(cW/days.length*0.65)));
 const step=cW/days.length;
 const totalBars=days.length*step;
 const xOff=pl+(cW-totalBars)/2;
 let h='';for(let i=0;i<=4;i++){const y=pt+cH*(1-i/4);const v=(maxH*i/4).toFixed(maxH>=10?0:1);
  h+='<line x1="'+pl+'" y1="'+y+'" x2="'+(W-pr)+'" y2="'+y+'" stroke="#252a3a"/>';
  h+='<text x="'+(pl-4)+'" y="'+(y+3)+'" fill="#6b7394" font-size="9" text-anchor="end">'+v+'</text>';}
 days.forEach((d,i)=>{const x=xOff+i*step+(step-bw)/2;const bh=d.h/maxH*cH;const y=pt+cH-bh;
  h+='<rect x="'+x+'" y="'+y+'" width="'+bw+'" height="'+Math.max(bh,1)+'" fill="var(--blue)" rx="2" opacity=".8"><title>'+d.d+': '+d.h.toFixed(1)+'h</title></rect>';
  if(days.length<=14||i%Math.ceil(days.length/7)===0)h+='<text x="'+(x+bw/2)+'" y="'+(H-4)+'" fill="#6b7394" font-size="8" text-anchor="middle">'+d.d.slice(5)+'</text>';});
 svg.innerHTML=h;}

/* ── Controller Config Viewer ── */
const CFG_START=0x42;
const CFG_MAP=[
 // DI4-5 Function & Delay — confirmed by live register tests
 {a:0x4B,n:'Aux Input 4 Function',u:'',s:1,g:'Aux I/O'},
 {a:0x4C,n:'Aux Input 4 Delay',u:'s',s:10,g:'Aux I/O'},
 {a:0x4D,n:'Aux Input 5 Function',u:'',s:1,g:'Aux I/O'},
 {a:0x4E,n:'Aux Input 5 Delay',u:'s',s:10,g:'Aux I/O'},
 // Timing (params 1-15)
 // 0x51 confirmed on the controller's panel (2026-12-09). 0x50 is Choke Time
 // according to SmartGen's PC software (its timer page); not yet checked on
 // the panel. Timers are whole seconds; only Switch On Delay is x0.1.
 {a:0x50,n:'Choke Time',u:'s',s:1,g:'Timing'},
 {a:0x51,n:'Start Delay',u:'s',s:1,g:'Timing'},
 {a:0x52,n:'Stop Delay',u:'s',s:1,g:'Timing'},
 {a:0x53,n:'Start Attempts',u:'',s:1,g:'Timing'},
 {a:0x54,n:'Preheat Time',u:'s',s:1,g:'Timing'},
 {a:0x55,n:'Cranking Time',u:'s',s:1,g:'Timing'},
 {a:0x56,n:'Crank Rest Time',u:'s',s:1,g:'Timing'},
 {a:0x57,n:'Safety On Delay',u:'s',s:1,g:'Timing'},
 {a:0x58,n:'Start Idle Time',u:'s',s:1,g:'Timing'},
 {a:0x59,n:'Warm-up Time',u:'s',s:1,g:'Timing'},
 {a:0x5A,n:'Cooling Time',u:'s',s:1,g:'Timing'},
 {a:0x5B,n:'Stop Idle Time',u:'s',s:1,g:'Timing'},
 {a:0x5C,n:'ETS Hold Time',u:'s',s:1,g:'Timing'},
 {a:0x5D,n:'After Stop Time',u:'s',s:1,g:'Timing'},
 {a:0x5E,n:'Switch On Delay',u:'s',s:10,g:'Timing'},
 // Electrical (params 16-18)
 {a:0x5F,n:'Flywheel Teeth',u:'',s:1,g:'Electrical'},
 {a:0x60,n:'Generator Poles',u:'',s:1,g:'Electrical'},
 {a:0x61,n:'Gen Abnormal Delay',u:'s',s:10,g:'Electrical'},
 // Protection (params 19-24)
 {a:0x62,n:'Gen Over Voltage',u:'V',s:1,g:'Protection'},
 {a:0x63,n:'Gen Under Voltage',u:'V',s:1,g:'Protection'},
 {a:0x64,n:'Under Speed',u:'RPM',s:1,g:'Protection'},
 {a:0x65,n:'Over Speed',u:'RPM',s:1,g:'Protection'},
 {a:0x66,n:'Under Frequency',u:'Hz',s:10,g:'Protection'},
 {a:0x67,n:'Over Frequency',u:'Hz',s:10,g:'Protection'},
 // Sensor shutdown thresholds (params 25-27)
 {a:0x68,n:'High Water Temp Shutdown',u:'\u00b0C',s:1,g:'Sensor Thresholds'},
 {a:0x69,n:'Low Oil Pressure Shutdown',u:'kPa',s:1,g:'Sensor Thresholds'},
 {a:0x6A,n:'Aux Sensor Shutdown',u:'',s:1,g:'Sensor Thresholds'},
 // Speed (params 28-29)
 {a:0x6B,n:'Speed Signal Delay',u:'s',s:10,g:'Speed'},
 {a:0x6C,n:'Rated Speed',u:'RPM',s:1,g:'Speed'},
 // Aux Input Active state (0=Closed, 1=Open) — stored separately from Function/Delay
 {a:0x6D,n:'Aux Input 1 Active',u:'',s:1,g:'Aux I/O'},
 {a:0x6E,n:'Aux Input 2 Active',u:'',s:1,g:'Aux I/O'},
 {a:0x6F,n:'Aux Input 3 Active',u:'',s:1,g:'Aux I/O'},
 {a:0x70,n:'Aux Input 4 Active',u:'',s:1,g:'Aux I/O'},
 {a:0x71,n:'Aux Input 5 Active',u:'',s:1,g:'Aux I/O'},
 // Battery (params 35-37, x10)
 {a:0x72,n:'Charging Failure Voltage',u:'V',s:10,g:'Battery'},
 {a:0x73,n:'Battery Over Voltage',u:'V',s:10,g:'Battery'},
 {a:0x74,n:'Battery Under Voltage',u:'V',s:10,g:'Battery'},
 // Governor / PID (params 38-47)
 {a:0x75,n:'Starting Angle',u:'\u00b0',s:1,g:'Governor / PID'},
 {a:0x76,n:'Crank Disconnect Angle',u:'\u00b0',s:1,g:'Governor / PID'},
 {a:0x77,n:'P Gain',u:'',s:1,g:'Governor / PID'},
 {a:0x78,n:'I Gain',u:'',s:1,g:'Governor / PID'},
 {a:0x79,n:'D Gain',u:'',s:1,g:'Governor / PID'},
 {a:0x7A,n:'Overall Gain',u:'',s:1,g:'Governor / PID'},
 {a:0x7B,n:'Gain Window',u:'',s:1,g:'Governor / PID'},
 {a:0x7C,n:'Window Gain',u:'',s:1,g:'Governor / PID'},
 {a:0x7D,n:'Position Gain',u:'',s:1,g:'Governor / PID'},
 {a:0x7E,n:'Compensation Gain',u:'',s:1,g:'Governor / PID'},
 // Aux Outputs (params 29-32)
 {a:0x7F,n:'Aux Output 1 Function',u:'',s:1,g:'Aux I/O'},
 {a:0x80,n:'Aux Output 2 Function',u:'',s:1,g:'Aux I/O'},
 {a:0x81,n:'Aux Output 3 Function',u:'',s:1,g:'Aux I/O'},
 {a:0x82,n:'Aux Output 4 Function',u:'',s:1,g:'Aux I/O'},
 // Aux Inputs 1-5: Function & Delay grouped here; Active is at 0x6D-0x71
 // DI1-2: 2 regs (fn, delay)
 // DI3-5: 2 regs (fn, delay) + 1 unknown at 0x8B/0x8E/0x91
 {a:0x83,n:'Reserved (0x83)',u:'',s:1,g:'Aux I/O'},
 {a:0x84,n:'Reserved (0x84)',u:'',s:1,g:'Aux I/O'},
 {a:0x85,n:'Aux Input 1 Function',u:'',s:1,g:'Aux I/O'},
 {a:0x86,n:'Aux Input 1 Delay',u:'s',s:10,g:'Aux I/O'},
 {a:0x87,n:'Aux Input 2 Function',u:'',s:1,g:'Aux I/O'},
 {a:0x88,n:'Aux Input 2 Delay',u:'s',s:10,g:'Aux I/O'},
 {a:0x89,n:'Aux Input 3 Function',u:'',s:1,g:'Aux I/O'},
 {a:0x8A,n:'Aux Input 3 Delay',u:'s',s:10,g:'Aux I/O'},
 {a:0x8B,n:'Reserved (0x8B)',u:'',s:1,g:'Aux I/O'},
 {a:0x8C,n:'Reserved (0x8C)',u:'',s:1,g:'Aux I/O'},
 {a:0x8D,n:'Reserved (0x8D)',u:'',s:1,g:'Aux I/O'},
 {a:0x8E,n:'Reserved (0x8E)',u:'',s:1,g:'Aux I/O'},
 {a:0x8F,n:'Reserved (0x8F)',u:'',s:1,g:'Aux I/O'},
 {a:0x90,n:'Reserved (0x90)',u:'',s:1,g:'Aux I/O'},
 {a:0x91,n:'Reserved (0x91)',u:'',s:1,g:'Aux I/O'},
 // Crank Disconnect (params 51-56)
 // Manual order (params 51-56); matches the values a live unit holds (1, 360, 14.0, 200, 0, 0)
 {a:0x95,n:'Crank Disc. Condition',u:'',s:1,g:'Crank Disconnect'},
 {a:0x96,n:'Crank Disc. Speed',u:'RPM',s:1,g:'Crank Disconnect'},
 {a:0x97,n:'Crank Disc. Frequency',u:'Hz',s:10,g:'Crank Disconnect'},
 {a:0x98,n:'Crank Disc. Oil Press.',u:'kPa',s:1,g:'Crank Disconnect'},
 {a:0x99,n:'High Temp Shutdown',u:'',s:1,g:'Crank Disconnect'},
 {a:0x9A,n:'Low Oil Press. Shutdown',u:'',s:1,g:'Crank Disconnect'},
 // Misc (params 57-61)
 {a:0x9B,n:'Voltage Input Mode',u:'',s:1,g:'Misc'},
 {a:0x9C,n:'Idling Speed',u:'RPM',s:1,g:'Misc'},
 {a:0x9D,n:'Idle Slope',u:'',s:1,g:'Misc'},
 {a:0x9E,n:'Idle Gain',u:'',s:1,g:'Misc'},
 {a:0x9F,n:'Controller Address',u:'',s:1,g:'Misc'},
 // Sensor types (params 80-87)
 {a:0xB0,n:'Water Temp Sensor Type',u:'',s:1,g:'Sensor Types'},
 {a:0xB1,n:'Oil Pressure Sensor Type',u:'',s:1,g:'Sensor Types'},
 {a:0xB2,n:'Aux Sensor Reuse',u:'',s:1,g:'Sensor Types'},
 {a:0xB3,n:'Aux Sensor Curve',u:'',s:1,g:'Sensor Types'},
 {a:0xB4,n:'Aux Sensor Shut. Inhibit',u:'',s:1,g:'Sensor Types'},
 {a:0xB5,n:'Temp Sensor Open Action',u:'',s:1,g:'Sensor Types'},
 {a:0xB6,n:'Oil Press. Sensor Open',u:'',s:1,g:'Sensor Types'},
 {a:0xB7,n:'Aux Sensor Open Action',u:'',s:1,g:'Sensor Types'},
 // Sensor warnings (params 91-93)
 {a:0xB8,n:'High Water Temp Warning',u:'\u00b0C',s:1,g:'Sensor Warnings'},
 {a:0xB9,n:'Low Oil Pressure Warning',u:'kPa',s:1,g:'Sensor Warnings'},
 {a:0xBA,n:'Aux Sensor Warning',u:'',s:1,g:'Sensor Warnings'},
 // Additional
 {a:0xBB,n:'Aux Input 6 Function',u:'',s:1,g:'Aux I/O'},
 {a:0xBC,n:'CT Change Ratio',u:'',s:1,g:'Electrical'},
 {a:0xBD,n:'Full-load Current',u:'A',s:1,g:'Electrical'},
 {a:0xBE,n:'Over Current',u:'%',s:1,g:'Protection'},
 // Sensor calibration curves
 // Water temp: resistances in 0.1 ohm, rising; the manual allows 0 to 1 kilohm. Oil pressure layout is inferred, not confirmed
 {a:0xCC,n:'Water Temp R1',u:'\u2126',s:10,g:'Calibration: Water Temp'},
 {a:0xCD,n:'Water Temp R2',u:'\u2126',s:10,g:'Calibration: Water Temp'},
 {a:0xCE,n:'Water Temp R3',u:'\u2126',s:10,g:'Calibration: Water Temp'},
 {a:0xCF,n:'Water Temp R4',u:'\u2126',s:10,g:'Calibration: Water Temp'},
 {a:0xD0,n:'Water Temp R5',u:'\u2126',s:10,g:'Calibration: Water Temp'},
 {a:0xD1,n:'Water Temp R6',u:'\u2126',s:10,g:'Calibration: Water Temp'},
 {a:0xD2,n:'Water Temp R7',u:'\u2126',s:10,g:'Calibration: Water Temp'},
 {a:0xD3,n:'Water Temp R8',u:'\u2126',s:10,g:'Calibration: Water Temp'},
 {a:0xD4,n:'Water Temp T1',u:'\u00b0C',s:1,g:'Calibration: Water Temp'},
 {a:0xD5,n:'Water Temp T2',u:'\u00b0C',s:1,g:'Calibration: Water Temp'},
 {a:0xD6,n:'Water Temp T3',u:'\u00b0C',s:1,g:'Calibration: Water Temp'},
 {a:0xD7,n:'Water Temp T4',u:'\u00b0C',s:1,g:'Calibration: Water Temp'},
 {a:0xD8,n:'Water Temp T5',u:'\u00b0C',s:1,g:'Calibration: Water Temp'},
 {a:0xD9,n:'Water Temp T6',u:'\u00b0C',s:1,g:'Calibration: Water Temp'},
 {a:0xDA,n:'Water Temp T7',u:'\u00b0C',s:1,g:'Calibration: Water Temp'},
 {a:0xDB,n:'Water Temp T8',u:'\u00b0C',s:1,g:'Calibration: Water Temp'},
 {a:0xDC,n:'Oil Press. R1',u:'\u2126',s:1,g:'Calibration: Oil Pressure'},
 {a:0xDD,n:'Oil Press. R2',u:'\u2126',s:1,g:'Calibration: Oil Pressure'},
 {a:0xDE,n:'Oil Press. R3',u:'\u2126',s:1,g:'Calibration: Oil Pressure'},
 {a:0xDF,n:'Oil Press. R4',u:'\u2126',s:1,g:'Calibration: Oil Pressure'},
 {a:0xE0,n:'Oil Press. R5',u:'\u2126',s:1,g:'Calibration: Oil Pressure'},
 {a:0xE1,n:'Oil Press. R6',u:'\u2126',s:1,g:'Calibration: Oil Pressure'},
 {a:0xE2,n:'Oil Press. R7',u:'\u2126',s:1,g:'Calibration: Oil Pressure'},
 {a:0xE3,n:'Oil Press. R8',u:'\u2126',s:1,g:'Calibration: Oil Pressure'},
 {a:0xE4,n:'Oil Press. P1',u:'kPa',s:1,g:'Calibration: Oil Pressure'},
 {a:0xE5,n:'Oil Press. P2',u:'kPa',s:1,g:'Calibration: Oil Pressure'},
 {a:0xE6,n:'Oil Press. P3',u:'kPa',s:1,g:'Calibration: Oil Pressure'},
 {a:0xE7,n:'Oil Press. P4',u:'kPa',s:1,g:'Calibration: Oil Pressure'},
 {a:0xE8,n:'Oil Press. P5',u:'kPa',s:1,g:'Calibration: Oil Pressure'},
 {a:0xE9,n:'Oil Press. P6',u:'kPa',s:1,g:'Calibration: Oil Pressure'},
];
/* Lookup labels from HSC941 User Manual (Tables 11-13) */
const LBL_AUX_OUT={0:'Not Used',1:'Common Alarm',2:'ETS Solenoid',3:'Idle Control',4:'Preheat',5:'Gen Close',6:'Excitation',7:'Gen Open',8:'Speed Up',9:'Speed Down',10:'Running Output',11:'Fuel Pump',12:'High-speed',13:'Auto Mode',14:'Fuel Relay',15:'Choke On',16:'Cooling Fan',17:'Reserved'};
const LBL_AUX_IN={0:'Not Used',1:'High Temp Alarm',2:'Low Oil Press Alarm',3:'Ext. Warning',4:'Ext. Shutdown',5:'Cooling Shutdown',6:'Gen Close Status',7:'60Hz Active',8:'Hi Temp Inhibit',9:'Low OP Inhibit',10:'Remote Start',11:'Low Fuel Warn',12:'Low Coolant Warn',13:'Low Fuel Shutdown',14:'Low Coolant Shutdown',15:'Auto Start Inhibit',16:'Low Oil Level'};
const LBL_SNSR={0:'None',1:'Custom Res',2:'VDO',3:'SGH',4:'SGD',5:'CURTIS',6:'DATCON',7:'VOLVO-EC',8:'SGX',9:'(4\u201320)mA',10:'(0\u20135)V',11:'Rsvd',12:'Rsvd'};
const LBL_SNSR_LVL={0:'None',1:'Custom Res',2:'SGH',3:'SGD',4:'(4\u201320)mA',5:'(0\u20135)V',6:'Rsvd',7:'Rsvd'};
const LBL_AUX_REUSE={0:'Digital Input 6',1:'Temp Sensor',2:'Pressure Sensor',3:'Level Sensor'};
const LBL_SNSR_OPEN={0:'Indication',1:'Warn',2:'Shutdown'};
const LBL_ACT={0:'Closed',1:'Open'};
const LBL_INHIBIT={0:'Enabled',1:'Inhibited'};
const CFG_LBL={};
[0x7F,0x80,0x81,0x82].forEach(a=>CFG_LBL[a]=LBL_AUX_OUT);
[0x85,0x87,0x89,0x4B,0x4D,0xBB].forEach(a=>CFG_LBL[a]=LBL_AUX_IN);
[0x8B,0x8E,0x91].forEach(a=>CFG_LBL[a]=LBL_ACT);
[0x6D,0x6E,0x6F,0x70,0x71].forEach(a=>CFG_LBL[a]=LBL_ACT);
CFG_LBL[0xB0]=LBL_SNSR;CFG_LBL[0xB1]=LBL_SNSR;CFG_LBL[0xB2]=LBL_AUX_REUSE;CFG_LBL[0xB3]=LBL_SNSR;
CFG_LBL[0xB4]=LBL_INHIBIT;CFG_LBL[0x99]=LBL_INHIBIT;CFG_LBL[0x9A]=LBL_INHIBIT;[0xB5,0xB6,0xB7].forEach(a=>CFG_LBL[a]=LBL_SNSR_OPEN);

let cfgData=null;
function loadCfg(){
 const st=document.getElementById('cfgStatus');
 st.textContent='Reading\u2026';st.className='cfg-status loading';
 fetch('/api/config').then(r=>r.json()).then(d=>{
  if(!d.ok){st.textContent=d.error||'Read failed';st.className='cfg-status err';return;}
  cfgData=d;
  st.textContent='OK';st.className='cfg-status ok';
  renderCfg(d);relabelIO(d);
 }).catch(()=>{st.textContent='Error';st.className='cfg-status err';});
}
function cfgVal(raw,scale){
 if(scale>1)return(raw/scale).toFixed(scale===10?1:2);
 return String(raw);
}
const CFG_HINT_RO='These values are read-only here. To change the confirmed settings from this page, set allow_settings_write: true on the web component; the rest are changed on the controller\u2019s front panel or with the PC software.';
const CFG_HINT_RW='Settings with a Change button can be edited here while the generator is stopped. Each change is written to the controller and read back. The rest are changed on the controller\u2019s front panel or with the PC software.';
const CFG_HINT_PIN=' Settings marked \u26a0 can stop the generator from running or protecting itself if set wrong, and ask for the settings PIN.';
const CFG_HINT_NOPIN=' Settings marked \u26a0 can stop the generator from running or protecting itself if set wrong; they stay locked until settings_pin_code is set on the web component.';
function cfgRw(addr){if(!cfgData||!cfgData.writable||!cfgData.rw)return null;return cfgData.rw.find(r=>r[0]===addr)||null;}
function cfgFmt(raw,p){const lk=CFG_LBL[p.a];if(lk&&lk[raw]!=null)return lk[raw];return cfgVal(raw,p.s)+(p.u?' '+p.u:'');}
function cfgEdit(addr){
 renderCfg(cfgData);
 const p=CFG_MAP.find(x=>x.a===addr),rw=cfgRw(addr),tr=document.getElementById('cfgRow'+addr);
 if(!p||!rw||!tr)return;
 const raw=cfgData.data[addr-cfgData.start],step=p.s>1?(1/p.s):1;
 tr.classList.add('editing');
 const lk=CFG_LBL[addr];
 if(lk){let o='';for(let v=rw[1];v<=rw[2];v++)o+='<option value="'+v+'"'+(v===raw?' selected':'')+'>'+(lk[v]!=null?lk[v]:'Option '+v)+' ('+v+')</option>';
  tr.querySelector('.cfg-val').innerHTML='<select class="cfg-in cfg-sel" id="cfgIn" aria-label="'+p.n+'">'+o+'</select>';}
 else tr.querySelector('.cfg-val').innerHTML='<input class="cfg-in" id="cfgIn" type="number" inputmode="decimal" min="'+(rw[1]/p.s)+'" max="'+(rw[2]/p.s)+'" step="'+step+'" value="'+cfgVal(raw,p.s)+'" aria-label="'+p.n+'">'+(p.u?'<span class="cfg-unit"> '+p.u+'</span>':'')+'<span class="cfg-rng">'+cfgVal(rw[1],p.s)+'\u2013'+cfgFmt(rw[2],p)+'</span>';
 tr.querySelector('.cfg-act').innerHTML='<button class="cfg-btn" onclick="renderCfg(cfgData)">Cancel</button><button class="cfg-btn pri" onclick="cfgSave('+addr+')">Save</button>';
 const inp=document.getElementById('cfgIn');inp.focus();if(inp.select)inp.select();
 inp.addEventListener('keydown',e=>{if(e.key==='Enter'){e.preventDefault();cfgSave(addr);}else if(e.key==='Escape'){e.preventDefault();renderCfg(cfgData);}});
}
function cfgSave(addr){
 const p=CFG_MAP.find(x=>x.a===addr),rw=cfgRw(addr),inp=document.getElementById('cfgIn');
 if(!p||!rw||!inp)return;
 const v=parseFloat(inp.value),raw=Math.round(v*p.s),old=cfgData.data[addr-cfgData.start];
 if(inp.value.trim()===''||isNaN(v)||Math.abs(v*p.s-raw)>1e-6||raw<rw[1]||raw>rw[2]){
  toast(p.n+' must be between '+cfgVal(rw[1],p.s)+' and '+cfgFmt(rw[2],p)+(p.s>1?'':', whole numbers only'),'err');inp.focus();return;}
 if(raw===old){renderCfg(cfgData);return;}
 askConfirm({title:'Change '+p.n+'?',msg:cfgFmt(old,p)+' \u2192 '+cfgFmt(raw,p)+'. The controller starts using the new value straight away.'+(rw[3]?' A wrong value here can stop the generator from running or protecting itself.':''),ok:'Change setting',pin:true,danger:!!rw[3],secret:!!rw[3],run:(pin)=>cfgWrite(addr,raw,pin)});
}
function cfgWrite(addr,raw,pin){
 const p=CFG_MAP.find(x=>x.a===addr),st=document.getElementById('cfgStatus');
 st.textContent='Writing\u2026';st.className='cfg-status loading';
 document.querySelectorAll('.cfg-btn').forEach(b=>b.disabled=true);
 fetch('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(pin?{addr:addr,value:raw,pin:pin}:{addr:addr,value:raw})})
 .then(r=>r.json()).then(d=>{
  if(d.value!=null)cfgData.data[addr-cfgData.start]=d.value;
  renderCfg(cfgData);
  if(d.ok){st.textContent='OK';st.className='cfg-status ok';toast(p.n+' is now '+cfgFmt(d.value,p),'ok');}
  else{st.textContent='Not changed';st.className='cfg-status err';toast(p.n+' was not changed: '+(d.error||'unknown error'),'err');}
 }).catch(()=>{renderCfg(cfgData);st.textContent='Error';st.className='cfg-status err';toast(p.n+': no answer from this device. Read the settings again to see whether it changed.','err');});
}
/* Custom temperature curve: all 16 points edited together, one PIN, written one register at a time */
const CV_GRP='Calibration: Water Temp',CV_R0=0xCC,CV_T0=0xD4,CV_N=8;
function cvAddrs(){const a=[];for(let i=0;i<2*CV_N;i++)a.push(CV_R0+i);return a;}
function cvEdit(){
 renderCfg(cfgData);
 cvAddrs().forEach(addr=>{
  const p=CFG_MAP.find(x=>x.a===addr),rw=cfgRw(addr),tr=document.getElementById('cfgRow'+addr);
  if(!p||!rw||!tr)return;
  tr.classList.add('editing');
  tr.querySelector('.cfg-val').innerHTML='<input class="cfg-in" id="cvIn'+addr+'" type="number" inputmode="decimal" min="'+(rw[1]/p.s)+'" max="'+(rw[2]/p.s)+'" step="'+(p.s>1?1/p.s:1)+'" value="'+cfgVal(cfgData.data[addr-cfgData.start],p.s)+'" aria-label="'+p.n+'"><span class="cfg-unit"> '+p.u+'</span>';
  tr.querySelector('.cfg-act').innerHTML='';
 });
 document.querySelector('#cvHd .cfg-hd-act').innerHTML='<button class="cfg-btn" onclick="renderCfg(cfgData)">Cancel</button><button class="cfg-btn pri" onclick="cvSave()">Save curve</button>';
 const f=document.getElementById('cvIn'+CV_R0);if(f){f.focus();f.select();}
}
function cvSave(){
 const nv={};let prev=null;
 for(const addr of cvAddrs()){
  const p=CFG_MAP.find(x=>x.a===addr),rw=cfgRw(addr),inp=document.getElementById('cvIn'+addr);
  if(!p||!rw||!inp)return;
  const v=parseFloat(inp.value),raw=Math.round(v*p.s);
  if(inp.value.trim()===''||isNaN(v)||Math.abs(v*p.s-raw)>1e-6||raw<rw[1]||raw>rw[2]){
   toast(p.n+' must be between '+cfgVal(rw[1],p.s)+' and '+cfgFmt(rw[2],p),'err');inp.focus();return;}
  if(addr<CV_T0){if(prev!=null&&raw<prev){toast(p.n+' is lower than the point before it. Resistances must rise from R1 to R8.','err');inp.focus();return;}prev=raw;}
  nv[addr]=raw;
 }
 const old=a=>cfgData.data[a-cfgData.start],ch=cvAddrs().filter(a=>nv[a]!==old(a));
 if(!ch.length){renderCfg(cfgData);return;}
 // Each resistance must stay between its neighbours at every step: raise from the top down, then lower from the bottom up
 const up=ch.filter(a=>a<CV_T0&&nv[a]>old(a)).reverse(),dn=ch.filter(a=>a<CV_T0&&nv[a]<old(a)),tt=ch.filter(a=>a>=CV_T0);
 const todo=up.concat(dn,tt).map(a=>[a,nv[a]]);
 askConfirm({title:'Save the temperature curve?',msg:todo.length+' of 16 points change. They are written one at a time and each is read back. A wrong curve makes the controller read the wrong water temperature, which can stop the generator from protecting itself.',ok:'Save curve',pin:true,danger:true,secret:true,run:(pin)=>cvWrite(todo,pin,0)});
}
function cvWrite(todo,pin,i){
 const st=document.getElementById('cfgStatus');
 if(i>=todo.length){renderCfg(cfgData);st.textContent='OK';st.className='cfg-status ok';toast('Temperature curve saved: '+todo.length+(todo.length===1?' point':' points')+' changed','ok');return;}
 const addr=todo[i][0],p=CFG_MAP.find(x=>x.a===addr);
 st.textContent='Writing '+(i+1)+' of '+todo.length+'\u2026';st.className='cfg-status loading';
 document.querySelectorAll('.cfg-btn').forEach(b=>b.disabled=true);
 const stop=why=>{renderCfg(cfgData);st.textContent='Not finished';st.className='cfg-status err';toast('Stopped at '+p.n+': '+why+'. '+i+' of '+todo.length+' points were written; the table shows what the controller has now.','err');};
 fetch('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({addr:addr,value:todo[i][1],pin:pin})})
 .then(r=>r.json()).then(d=>{
  if(d.value!=null)cfgData.data[addr-cfgData.start]=d.value;
  if(d.ok)cvWrite(todo,pin,i+1);else stop(d.error||'unknown error');
 }).catch(()=>stop('no answer from this device'));
}
function renderCfg(d){
 const start=d.start,data=d.data;
 const hint=document.getElementById('cfgHint');if(hint)hint.textContent=d.writable?CFG_HINT_RW+(d.danger?CFG_HINT_PIN:CFG_HINT_NOPIN):CFG_HINT_RO;
 // Build grouped parameter display
 const groups={};
 CFG_MAP.forEach(p=>{
  const idx=p.a-start;
  if(idx<0||idx>=data.length)return;
  if(!groups[p.g])groups[p.g]=[];
  groups[p.g].push({name:p.n,val:cfgVal(data[idx],p.s),unit:p.u,addr:p.a,raw:data[idx]});
 });
 let h='';
 for(const g in groups){
  const cv=g===CV_GRP&&d.writable&&d.danger&&cfgRw(CV_R0);
  h+='<div class="cfg-grp"><div class="cfg-grp-hd"'+(cv?' id="cvHd"':'')+'>'+g+(cv?'<span class="cfg-hd-act"><button class="cfg-btn" onclick="cvEdit()">Edit curve</button></span>':'')+'</div>'+(cv?'<div class="cfg-note">Used only while Water Temp Sensor Type is Custom Res. Resistances must rise from R1 to R8.</div>':'')+'<table class="cfg-tbl">';
  groups[g].forEach(r=>{
   const lk=CFG_LBL[r.addr],lb=lk&&lk[r.raw]!=null?lk[r.raw]:null;
   const rw=cfgRw(r.addr);
   h+='<tr id="cfgRow'+r.addr+'"><td class="cfg-name">'+r.name+(rw&&rw[3]?' <span class="cfg-warn" title="Can stop the generator from running or protecting itself if set wrong">\u26a0</span>':'')+'</td><td class="cfg-val">';
   if(lb!=null)h+=lb+'<span class="cfg-lbl">('+r.raw+')</span>';
   else{h+=r.val;if(r.unit)h+='<span class="cfg-unit"> '+r.unit+'</span>';}
   h+='</td><td class="cfg-reg">0x'+r.addr.toString(16).toUpperCase().padStart(4,'0')+'</td>';
   if(d.writable)h+='<td class="cfg-act">'+(rw&&(!rw[3]||d.danger)?'<button class="cfg-btn" onclick="cfgEdit('+r.addr+')" aria-label="Change '+r.name+'">Change</button>':(rw?'<span class="cfg-locked">Locked</span>':''))+'</td>';
   h+='</tr>';
  });
  h+='</table></div>';
 }
 // Raw register dump toggle
 h+='<button class="cfg-raw-toggle" onclick="this.nextElementSibling.classList.toggle(\'show\')">Show/Hide All Registers</button>';
 h+='<div class="cfg-raw"><table class="cfg-raw-tbl">';
 for(let i=0;i<data.length;i++){
  const addr=start+i;
  const mapped=CFG_MAP.find(p=>p.a===addr);
  h+='<tr><td class="rr-addr">0x'+addr.toString(16).toUpperCase().padStart(4,'0')+'</td>';
  h+='<td class="rr-hex">0x'+data[i].toString(16).toUpperCase().padStart(4,'0')+'</td>';
  h+='<td class="rr-dec">'+data[i]+'</td>';
  h+='<td>'+(mapped?mapped.n:'')+'</td></tr>';
 }
 h+='</table></div>';
 document.getElementById('cfgContent').innerHTML=h;
}
function relabelIO(d){
 if(!d||!d.data)return;const s=d.start,dt=d.data;
 const ioMap=[
  {io:'aux_out1',a:0x7F,t:LBL_AUX_OUT},{io:'aux_out2',a:0x80,t:LBL_AUX_OUT},
  {io:'aux_out3',a:0x81,t:LBL_AUX_OUT},{io:'aux_out4',a:0x82,t:LBL_AUX_OUT},
  {io:'aux_in1',a:0x85,t:LBL_AUX_IN},{io:'aux_in2',a:0x87,t:LBL_AUX_IN},
  {io:'aux_in3',a:0x89,t:LBL_AUX_IN},{io:'aux_in4',a:0x4B,t:LBL_AUX_IN},
  {io:'aux_in5',a:0x4D,t:LBL_AUX_IN},{io:'aux_in6',a:0xBB,t:LBL_AUX_IN}
 ];
 ioMap.forEach(m=>{
  const idx=m.a-s;if(idx<0||idx>=dt.length)return;
  const v=dt[idx],lbl=m.t[v];
  if(v===0)return;
  const el=document.querySelector('#io_'+m.io+' .io-lbl');
  if(el)el.textContent=lbl!=null?lbl:'Function '+v;
 });
}

/* ── Multi-language ── */
const I18N={es:{'Monitoring':'Monitoreo','Configuration':'Configuraci\u00f3n','Controller':'Controlador','History':'Historial','Controls':'Controles','Generator Output':'Salida Generador','Engine':'Motor','Alarms':'Alarmas','Inputs / Outputs':'E/S','Fuel Estimate':'Combustible','Exercise Schedule':'Ejercicio','Relay Thermostat':'Termostato','Maintenance Tracker':'Mantenimiento','Controller Parameters':'Par\u00e1metros del Controlador','Runtime &amp; Totals':'Totales','Runtime History':'Historial Ejecuci\u00f3n','Event Log':'Registro','Board Relays':'Rel\u00e9s','Ignition Module':'M\u00f3dulo de Encendido','Chargers':'Cargadores'},fr:{'Monitoring':'Surveillance','Configuration':'Configuration','Controller':'Contr\u00f4leur','History':'Historique','Controls':'Commandes','Generator Output':'Sortie G\u00e9n\u00e9rateur','Engine':'Moteur','Alarms':'Alarmes','Inputs / Outputs':'E/S','Fuel Estimate':'Carburant','Exercise Schedule':'Exercice','Relay Thermostat':'Thermostat','Maintenance Tracker':'Maintenance','Controller Parameters':'Param\u00e8tres Contr\u00f4leur','Runtime &amp; Totals':'Totaux','Runtime History':'Historique','Event Log':'Journal','Board Relays':'Relais','Ignition Module':'Module Allumage','Chargers':'Chargeurs'}};
let i18nDone=false;
function applyI18n(lang){if(i18nDone||!lang||lang==='en')return;const t=I18N[lang];if(!t)return;i18nDone=true;
 document.querySelectorAll('.nav-tab').forEach(e=>{const k=e.textContent.trim();if(t[k])e.textContent=t[k];});
 document.querySelectorAll('.card-hd h2').forEach(e=>{const k=e.innerHTML.trim();if(t[k])e.innerHTML=t[k];});}
</script>
</body>
</html>)rawliteral";

// ============================================================
//  Component lifecycle
// ============================================================

void SmartgenHSC941Web::setup() {
  ESP_LOGCONFIG(TAG, "Setting up SmartGen HSC941 Web UI...");
  this->data_mutex_ = xSemaphoreCreateMutex();
  if (!this->data_mutex_) {
    ESP_LOGE(TAG, "Failed to create data mutex");
  }
  this->init_spiffs_();
  this->load_event_log_();
  this->load_exercise_config_();
  this->load_thermostat_config_();
  this->init_maint_defaults_();
  this->load_maintenance_config_();
  this->load_fuel_config_();
  this->load_runtime_history_();
  this->init_buzzer_();
  this->start_server_();
  this->log_event("System booted");
}

void SmartgenHSC941Web::loop() {
  uint32_t now = millis();
  // Check exercise schedule every 1 second
  if (now - this->last_exercise_check_ >= 1000) {
    this->last_exercise_check_ = now;
    if (this->exercise_state_ != ExerciseState::IDLE) {
      this->exercise_step_();
    } else {
      this->check_exercise_schedule_();
    }
    // An exercise run that will not take the load: the chargers are not
    // paused for a transfer that is not coming (see genset_charger).
    if (this->controller_ != nullptr) {
      const ExerciseState st = this->exercise_state_;
      const bool running = st == ExerciseState::STARTING || st == ExerciseState::RUNNING || st == ExerciseState::COOLDOWN ||
                           st == ExerciseState::STOPPING || st == ExerciseState::COMMS_LOST;
      this->controller_->set_exercise_unloaded(running && !this->exercise_cfg_.load_transfer);
    }
  }
  // Check thermostat every 5 seconds
  if (now - this->last_thermostat_check_ >= 5000) {
    this->last_thermostat_check_ = now;
    this->thermostat_step_();
  }
  // Check alarm transitions every 2 seconds
  if (now - this->last_alarm_check_ >= 2000) {
    this->last_alarm_check_ = now;
    this->check_alarm_transitions_();
  }
  // Check runtime history every 60 seconds
  if (now - this->last_hist_check_ >= 60000) {
    this->last_hist_check_ = now;
    this->check_runtime_history_();
  }
  // Sample battery voltage every 30 seconds
  if (now - this->last_batt_sample_ >= 30000) {
    this->last_batt_sample_ = now;
    this->sample_battery_voltage_();
  }
}

float SmartgenHSC941Web::get_effective_burn_rate() const {
  float idle = this->burn_rate_idle_;
  float full = this->burn_rate_full_;
  if (idle <= 0 && full <= 0)
    return 0;
  float load_pct = 0;
  if (this->controller_) {
    auto *s = this->controller_->get_output_load_percent_sensor();
    if (s && s->has_state() && !std::isnan(s->state)) {
      load_pct = s->state;
      if (load_pct < 0) load_pct = 0;
      if (load_pct > 100) load_pct = 100;
    }
  }
  return idle + (full - idle) * (load_pct / 100.0f);
}

void SmartgenHSC941Web::dump_config() {
  ESP_LOGCONFIG(TAG, "SmartGen HSC941 Web UI:");
  ESP_LOGCONFIG(TAG, "  Port: %u", this->port_);
  if (this->server_) {
    ESP_LOGCONFIG(TAG, "  Server: running");
  } else {
    ESP_LOGCONFIG(TAG, "  Server: FAILED to start");
  }
  ESP_LOGCONFIG(TAG, "  Exercise: %s", this->exercise_cfg_.enabled ? "enabled" : "disabled");
  if (this->exercise_cfg_.enabled) {
    const char *days[] = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat","Daily"};
    ESP_LOGCONFIG(TAG, "  Exercise schedule: %s %02u:%02u for %u min",
                  days[this->exercise_cfg_.day > 7 ? 7 : this->exercise_cfg_.day],
                  this->exercise_cfg_.hour, this->exercise_cfg_.minute,
                  this->exercise_cfg_.duration_min);
  }
  if (this->tank_size_liters_ > 0) {
    const char *u = (this->fuel_unit_ == "gph") ? "gal" : "L";
    const char *ru = (this->fuel_unit_ == "gph") ? "gph" : "lph";
    ESP_LOGCONFIG(TAG, "  Fuel: %.0f%s tank, %s, idle %.2f %s, full %.2f %s",
                  this->tank_size_liters_, u, this->fuel_type_.c_str(),
                  this->burn_rate_idle_, ru, this->burn_rate_full_, ru);
  }
  ESP_LOGCONFIG(TAG, "  Language: %s", this->language_.c_str());
  if (this->mains_sensor_) {
    ESP_LOGCONFIG(TAG, "  Mains sensor: configured");
  }
  if (this->buzzer_pin_ >= 0) {
    ESP_LOGCONFIG(TAG, "  Buzzer: GPIO%d", this->buzzer_pin_);
  }
  if (!this->pin_code_.empty()) {
    ESP_LOGCONFIG(TAG, "  PIN lock: configured (4-digit)");
  }
}

// ============================================================
//  Exercise NVS persistence
// ============================================================
static const char *NVS_NAMESPACE = "genset_ex";
static const char *NVS_KEY = "config";

void SmartgenHSC941Web::load_exercise_config_() {
  nvs_handle_t handle;
  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);
  if (err != ESP_OK) {
    ESP_LOGD(TAG, "No exercise config in NVS (first boot)");
    return;
  }
  size_t len = 0;
  err = nvs_get_str(handle, NVS_KEY, nullptr, &len);
  if (err == ESP_OK && len > 0) {
    char *buf = new char[len];
    nvs_get_str(handle, NVS_KEY, buf, &len);
    // Simple parse: {"enabled":true,"day":1,"hour":10,"minute":0,"duration":15,"load_transfer":false}
    auto find_int = [&](const char *key) -> int {
      const char *p = strstr(buf, key);
      if (!p) return -1;
      p = strchr(p, ':');
      if (!p) return -1;
      return atoi(p + 1);
    };
    this->exercise_cfg_.enabled = (strstr(buf, "\"enabled\":true") != nullptr);
    int v;
    if ((v = find_int("\"day\"")) >= 0) this->exercise_cfg_.day = v;
    if ((v = find_int("\"hour\"")) >= 0) this->exercise_cfg_.hour = v;
    if ((v = find_int("\"minute\"")) >= 0) this->exercise_cfg_.minute = v;
    if ((v = find_int("\"duration\"")) >= 0) this->exercise_cfg_.duration_min = v;
    this->exercise_cfg_.load_transfer = (strstr(buf, "\"load_transfer\":true") != nullptr);
    delete[] buf;
    ESP_LOGI(TAG, "Loaded exercise config: %s day=%u %02u:%02u dur=%umin xfer=%s",
             this->exercise_cfg_.enabled ? "ON" : "OFF",
             this->exercise_cfg_.day, this->exercise_cfg_.hour, this->exercise_cfg_.minute,
             this->exercise_cfg_.duration_min,
             this->exercise_cfg_.load_transfer ? "yes" : "no");
  }
  nvs_close(handle);
}

void SmartgenHSC941Web::save_exercise_config_() {
  nvs_handle_t handle;
  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Failed to open NVS for writing: %s", esp_err_to_name(err));
    return;
  }
  char json[192];
  snprintf(json, sizeof(json),
           "{\"enabled\":%s,\"day\":%u,\"hour\":%u,\"minute\":%u,\"duration\":%u,\"load_transfer\":%s}",
           this->exercise_cfg_.enabled ? "true" : "false",
           this->exercise_cfg_.day, this->exercise_cfg_.hour, this->exercise_cfg_.minute,
           this->exercise_cfg_.duration_min,
           this->exercise_cfg_.load_transfer ? "true" : "false");
  nvs_set_str(handle, NVS_KEY, json);
  nvs_commit(handle);
  nvs_close(handle);
  ESP_LOGI(TAG, "Saved exercise config: %s", json);
}

// ============================================================
//  Thermostat NVS persistence
// ============================================================
static const char *NVS_THERMO_NS = "genset_th";
static const char *NVS_THERMO_KEY = "config";

float SmartgenHSC941Web::get_sensor_value_by_key_(const std::string &key) const {
  if (key == "water_temp" && this->controller_) {
    auto *s = this->controller_->get_water_temp_sensor();
    if (s && s->has_state()) return s->state;
  } else if (key == "aux1" && this->controller_) {
    auto *s = this->controller_->get_aux_sensor_1();
    if (s && s->has_state()) return s->state;
  } else if (key == "ambient_temp" && this->ambient_temp_) {
    if (this->ambient_temp_->has_state()) return this->ambient_temp_->state;
  }
  return NAN;
}

void SmartgenHSC941Web::load_thermostat_config_() {
  nvs_handle_t handle;
  esp_err_t err = nvs_open(NVS_THERMO_NS, NVS_READONLY, &handle);
  if (err != ESP_OK) {
    ESP_LOGD(TAG, "No thermostat config in NVS (first boot)");
    return;
  }
  size_t len = 0;
  err = nvs_get_str(handle, NVS_THERMO_KEY, nullptr, &len);
  if (err == ESP_OK && len > 0) {
    char *buf = new char[len];
    nvs_get_str(handle, NVS_THERMO_KEY, buf, &len);
    // Format: array of per-relay configs:
    // [{"e":1,"s":"water_temp","on":5.0,"off":10.0}, ...]
    const char *p = buf;
    uint8_t idx = 0;
    while (idx < MAX_RELAYS) {
      const char *start = strchr(p, '{');
      if (!start) break;
      const char *end = strchr(start, '}');
      if (!end) break;
      // Only look inside this object — an unbounded strstr() would pick up
      // a later relay's flag.
      const char *e1 = strstr(start, "\"e\":1");
      const char *e2 = strstr(start, "\"e\":true");
      this->relay_thermostats_[idx].enabled = (e1 && e1 < end) || (e2 && e2 < end);
      const char *sk = strstr(start, "\"s\":\"");
      if (sk && sk < end) {
        sk += 5;
        const char *sq = strchr(sk, '"');
        if (sq && sq < end) {
          this->relay_thermostats_[idx].sensor_key = std::string(sk, sq - sk);
        }
      }
      const char *onp = strstr(start, "\"on\":");
      if (onp && onp < end) {
        this->relay_thermostats_[idx].on_below = strtof(onp + 5, nullptr);
      }
      const char *offp = strstr(start, "\"off\":");
      if (offp && offp < end) {
        this->relay_thermostats_[idx].off_above = strtof(offp + 6, nullptr);
      }
      idx++;
      p = end + 1;
    }
    delete[] buf;
    ESP_LOGI(TAG, "Loaded thermostat config for %u relays", idx);
  }
  nvs_close(handle);
}

void SmartgenHSC941Web::save_thermostat_config_() {
  nvs_handle_t handle;
  esp_err_t err = nvs_open(NVS_THERMO_NS, NVS_READWRITE, &handle);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Failed to open NVS for thermostat write: %s", esp_err_to_name(err));
    return;
  }
  std::string json;
  json.reserve(512);
  json += '[';
  for (uint8_t i = 0; i < MAX_RELAYS; i++) {
    if (i > 0) json += ',';
    const auto &t = this->relay_thermostats_[i];
    json += "{\"e\":";
    json += t.enabled ? "1" : "0";
    json += ",\"s\":\"";
    json += t.sensor_key;
    json += "\",\"on\":";
    char fbuf[16];
    snprintf(fbuf, sizeof(fbuf), "%.1f", t.on_below);
    json += fbuf;
    json += ",\"off\":";
    snprintf(fbuf, sizeof(fbuf), "%.1f", t.off_above);
    json += fbuf;
    json += '}';
  }
  json += ']';
  nvs_set_str(handle, NVS_THERMO_KEY, json.c_str());
  nvs_commit(handle);
  nvs_close(handle);
  ESP_LOGI(TAG, "Saved thermostat config");
}

void SmartgenHSC941Web::thermostat_step_() {
  for (uint8_t i = 0; i < MAX_RELAYS; i++) {
    const auto &t = this->relay_thermostats_[i];
    if (!t.enabled || t.sensor_key.empty()) continue;
    if (this->relays_[i].sw == nullptr) continue;

    float val = this->get_sensor_value_by_key_(t.sensor_key);
    if (std::isnan(val)) continue;

    bool currently_on = this->relays_[i].sw->state;
    if (!currently_on && val < t.on_below) {
      this->relays_[i].sw->turn_on();
      ESP_LOGI(TAG, "Thermostat: Relay %u ON (%.1f < %.1f)", i + 1, val, t.on_below);
      char msg[64];
      snprintf(msg, sizeof(msg), "Thermostat: %s ON (%.1f\u00b0 < %.1f\u00b0)",
               this->relays_[i].name.c_str(), val, t.on_below);
      this->log_event(msg);
    } else if (currently_on && val > t.off_above) {
      this->relays_[i].sw->turn_off();
      ESP_LOGI(TAG, "Thermostat: Relay %u OFF (%.1f > %.1f)", i + 1, val, t.off_above);
      char msg[64];
      snprintf(msg, sizeof(msg), "Thermostat: %s OFF (%.1f\u00b0 > %.1f\u00b0)",
               this->relays_[i].name.c_str(), val, t.off_above);
      this->log_event(msg);
    }
  }
}

// ============================================================
//  Event Log — SPIFFS-backed persistent log
// ============================================================
static const char *SPIFFS_PARTITION = "eventlog";
static const char *SPIFFS_BASE_PATH = "/eventlog";
static const char *LOG_FILE_PATH = "/eventlog/events.log";
// Max file size ~192KB (leave headroom in 256KB partition)
static const size_t MAX_LOG_FILE_SIZE = 192 * 1024;

void SmartgenHSC941Web::init_spiffs_() {
  esp_vfs_spiffs_conf_t conf = {
    .base_path = SPIFFS_BASE_PATH,
    .partition_label = SPIFFS_PARTITION,
    .max_files = 2,
    .format_if_mount_failed = true,
  };
  esp_err_t err = esp_vfs_spiffs_register(&conf);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Failed to mount SPIFFS '%s': %s", SPIFFS_PARTITION, esp_err_to_name(err));
    return;
  }
  this->spiffs_mounted_ = true;

  size_t total = 0, used = 0;
  esp_spiffs_info(SPIFFS_PARTITION, &total, &used);
  ESP_LOGI(TAG, "SPIFFS '%s' mounted: %u/%u bytes used", SPIFFS_PARTITION, used, total);
}

void SmartgenHSC941Web::load_event_log_() {
  if (!this->spiffs_mounted_) return;

  FILE *f = fopen(LOG_FILE_PATH, "r");
  if (!f) {
    ESP_LOGD(TAG, "No event log file (first boot)");
    return;
  }

  char line[256];
  uint16_t count = 0;
  while (fgets(line, sizeof(line), f) != nullptr) {
    // Format: <timestamp>\t<message>\n
    char *tab = strchr(line, '\t');
    if (!tab) continue;
    *tab = '\0';
    char *msg = tab + 1;
    // Strip trailing newline
    char *nl = strchr(msg, '\n');
    if (nl) *nl = '\0';

    EventEntry entry;
    entry.timestamp = (time_t)strtoll(line, nullptr, 10);
    entry.message = msg;
    this->event_log_.push_back(std::move(entry));
    count++;
  }
  fclose(f);

  // If log exceeds capacity, trim oldest
  if (this->event_log_.size() > MAX_LOG_ENTRIES) {
    size_t excess = this->event_log_.size() - MAX_LOG_ENTRIES;
    this->event_log_.erase(this->event_log_.begin(), this->event_log_.begin() + excess);
  }
  this->event_log_generation_ = this->event_log_generation_ + 1;

  ESP_LOGI(TAG, "Loaded %u events from log file", count);
}

void SmartgenHSC941Web::append_event_to_file_(const std::string &message, time_t ts) {
  if (!this->spiffs_mounted_) return;

  // Check file size — if too large, truncate to last half
  struct stat st;
  if (stat(LOG_FILE_PATH, &st) == 0 && (size_t)st.st_size > MAX_LOG_FILE_SIZE) {
    ESP_LOGW(TAG, "Event log file %.1fKB > %.1fKB limit, truncating",
             st.st_size / 1024.0f, MAX_LOG_FILE_SIZE / 1024.0f);
    // Read last half of file
    FILE *f = fopen(LOG_FILE_PATH, "r");
    if (f) {
      fseek(f, st.st_size / 2, SEEK_SET);
      // Skip to next newline to avoid partial line
      char ch;
      while (fread(&ch, 1, 1, f) == 1 && ch != '\n') {}
      // Read remainder
      std::string remainder;
      char buf[512];
      size_t n;
      while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
        remainder.append(buf, n);
      }
      fclose(f);
      // Rewrite file with remainder
      f = fopen(LOG_FILE_PATH, "w");
      if (f) {
        fwrite(remainder.data(), 1, remainder.size(), f);
        fclose(f);
      }
    }
  }

  FILE *f = fopen(LOG_FILE_PATH, "a");
  if (!f) {
    ESP_LOGE(TAG, "Failed to open event log for append");
    return;
  }
  fprintf(f, "%lld\t%s\n", (long long)ts, message.c_str());
  fclose(f);
}

void SmartgenHSC941Web::clear_event_log_file_() {
  if (this->data_mutex_) xSemaphoreTake(this->data_mutex_, portMAX_DELAY);
  this->event_log_.clear();
  this->event_log_generation_ = this->event_log_generation_ + 1;
  if (this->data_mutex_) xSemaphoreGive(this->data_mutex_);
  if (this->spiffs_mounted_) {
    unlink(LOG_FILE_PATH);
    ESP_LOGI(TAG, "Event log cleared");
  }
}

void SmartgenHSC941Web::log_event(const std::string &message) {
  time_t now_t = time(nullptr);
  EventEntry entry;
  entry.timestamp = now_t;
  entry.message = message;

  // Guard the vector — log_event() is called from both the main loop and the
  // HTTP task. Release before the (slow) file append, which needs no lock.
  if (this->data_mutex_) xSemaphoreTake(this->data_mutex_, portMAX_DELAY);
  this->event_log_.push_back(std::move(entry));
  // Trim if over capacity
  if (this->event_log_.size() > MAX_LOG_ENTRIES) {
    this->event_log_.erase(this->event_log_.begin());
  }
  this->event_log_generation_ = this->event_log_generation_ + 1;
  if (this->data_mutex_) xSemaphoreGive(this->data_mutex_);

  this->append_event_to_file_(message, now_t);
  ESP_LOGI(TAG, "Event: %s", message.c_str());
}

std::vector<EventEntry> SmartgenHSC941Web::get_event_log_copy() {
  if (this->data_mutex_) xSemaphoreTake(this->data_mutex_, portMAX_DELAY);
  std::vector<EventEntry> copy = this->event_log_;
  if (this->data_mutex_) xSemaphoreGive(this->data_mutex_);
  return copy;
}

void SmartgenHSC941Web::check_alarm_transitions_() {
  if (!this->controller_) return;

  bool connected = this->controller_->is_connected();
  bool shutdown = this->controller_->is_any_shutdown();
  bool engine_running = this->controller_->is_engine_running();
  bool auto_mode = this->controller_->is_in_auto_mode();
  bool manual_mode = this->controller_->is_in_manual_mode();
  bool stop_mode = this->controller_->is_in_stop_mode();
  bool estop = this->controller_->is_emergency_stop();
  bool gen_on_load = this->controller_->is_gen_on_load();

  // Connection state change
  if (connected != this->prev_connected_) {
    if (connected) {
      this->log_event("Controller communication restored");
    } else {
      char msg[80];
      snprintf(msg, sizeof(msg), "Controller communication lost: %s", this->controller_->get_link_error_text());
      this->log_event(msg);
    }
    this->prev_connected_ = connected;
  }

  if (!connected) return;  // Don't log sensor transitions when disconnected

  // Shutdown state change
  if (shutdown != this->prev_shutdown_) {
    this->log_event(shutdown ? "SHUTDOWN condition active" : "Shutdown condition cleared");
    this->prev_shutdown_ = shutdown;
  }

  // Emergency stop
  if (estop != this->prev_estop_) {
    this->log_event(estop ? "EMERGENCY STOP activated" : "Emergency stop cleared");
    this->prev_estop_ = estop;
  }

  // Engine running state change
  if (engine_running != this->prev_engine_running_) {
    if (engine_running) {
      char msg[48];
      snprintf(msg, sizeof(msg), "Engine started (%.0f RPM)", this->controller_->get_engine_rpm());
      this->log_event(msg);
    } else {
      this->log_event("Engine stopped");
    }
    this->prev_engine_running_ = engine_running;
  }

  // Controller mode changes (physical panel buttons)
  if (auto_mode != this->prev_auto_mode_) {
    if (auto_mode) this->log_event("Panel: switched to AUTO mode");
    this->prev_auto_mode_ = auto_mode;
  }
  if (manual_mode != this->prev_manual_mode_) {
    if (manual_mode) this->log_event("Panel: switched to MANUAL mode");
    this->prev_manual_mode_ = manual_mode;
  }
  if (stop_mode != this->prev_stop_mode_) {
    if (stop_mode) this->log_event("Panel: switched to STOP mode");
    this->prev_stop_mode_ = stop_mode;
  }

  // Generator load state change (transfer switch)
  if (gen_on_load != this->prev_gen_on_load_) {
    this->log_event(gen_on_load ? "Generator ON LOAD (transfer switch closed)" : "Generator OFF LOAD (transfer switch opened)");
    this->prev_gen_on_load_ = gen_on_load;
  }

  // Board buzzer alarm
  bool any_alarm = shutdown || estop;
  if (any_alarm && !this->buzzer_silenced_ && this->buzzer_pin_ >= 0 && !this->buzzer_active_) {
    this->buzzer_start_();
    this->buzzer_active_ = true;
    ESP_LOGW(TAG, "Alarm buzzer activated");
  }
  if (!any_alarm) {
    if (this->buzzer_active_) {
      this->buzzer_stop_();
      this->buzzer_active_ = false;
      ESP_LOGI(TAG, "Alarm buzzer deactivated");
    }
    // Silencing only lasts for the alarm it was pressed on. (Silence clears
    // buzzer_active_, so this must not depend on it or the buzzer stays muted
    // until reboot.)
    this->buzzer_silenced_ = false;
  }
}

// ============================================================
//  Buzzer — direct LEDC tone on dedicated timer/channel
// ============================================================
static const ledc_timer_t BUZZER_TIMER = LEDC_TIMER_3;
static const ledc_channel_t BUZZER_CHANNEL = LEDC_CHANNEL_7;
static const ledc_mode_t BUZZER_SPEED = LEDC_LOW_SPEED_MODE;

void SmartgenHSC941Web::init_buzzer_() {
  if (this->buzzer_pin_ < 0) return;

  ledc_timer_config_t timer_conf = {};
  timer_conf.speed_mode = BUZZER_SPEED;
  timer_conf.timer_num = BUZZER_TIMER;
  timer_conf.duty_resolution = LEDC_TIMER_10_BIT;
  timer_conf.freq_hz = 2700;  // Typical piezo resonance frequency
  timer_conf.clk_cfg = LEDC_AUTO_CLK;
  esp_err_t err = ledc_timer_config(&timer_conf);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Buzzer LEDC timer config failed: %s", esp_err_to_name(err));
    this->buzzer_pin_ = -1;
    return;
  }

  ledc_channel_config_t chan_conf = {};
  chan_conf.speed_mode = BUZZER_SPEED;
  chan_conf.channel = BUZZER_CHANNEL;
  chan_conf.timer_sel = BUZZER_TIMER;
  chan_conf.intr_type = LEDC_INTR_DISABLE;
  chan_conf.gpio_num = this->buzzer_pin_;
  chan_conf.duty = 0;
  chan_conf.hpoint = 0;
  err = ledc_channel_config(&chan_conf);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Buzzer LEDC channel config failed: %s", esp_err_to_name(err));
    this->buzzer_pin_ = -1;
    return;
  }

  ESP_LOGI(TAG, "Buzzer initialized on GPIO%d (2700 Hz, LEDC timer %d channel %d)",
           this->buzzer_pin_, BUZZER_TIMER, BUZZER_CHANNEL);
}

void SmartgenHSC941Web::buzzer_start_() {
  if (this->buzzer_pin_ < 0) return;
  ledc_set_duty(BUZZER_SPEED, BUZZER_CHANNEL, 512);  // 50% of 1024 (10-bit)
  ledc_update_duty(BUZZER_SPEED, BUZZER_CHANNEL);
}

void SmartgenHSC941Web::buzzer_stop_() {
  if (this->buzzer_pin_ < 0) return;
  ledc_set_duty(BUZZER_SPEED, BUZZER_CHANNEL, 0);
  ledc_update_duty(BUZZER_SPEED, BUZZER_CHANNEL);
}

// ============================================================
//  Maintenance Tracker — NVS-backed service intervals
// ============================================================
static const char *NVS_MAINT_NS = "genset_mt";
static const char *NVS_MAINT_KEY = "config";

void SmartgenHSC941Web::init_maint_defaults_() {
  this->maint_items_[0] = {"Oil Change", 250, 0};
  this->maint_items_[1] = {"Air Filter", 500, 0};
  this->maint_items_[2] = {"Coolant Service", 1000, 0};
  this->maint_items_[3] = {"Belt Inspection", 500, 0};
  this->maint_items_[4] = {"Battery Service", 500, 0};
}

void SmartgenHSC941Web::load_maintenance_config_() {
  nvs_handle_t handle;
  if (nvs_open(NVS_MAINT_NS, NVS_READONLY, &handle) != ESP_OK) return;
  size_t len = 0;
  if (nvs_get_str(handle, NVS_MAINT_KEY, nullptr, &len) == ESP_OK && len > 0) {
    char *buf = new char[len];
    nvs_get_str(handle, NVS_MAINT_KEY, buf, &len);
    // Parse: [{"n":"Oil Change","i":250,"r":0.0}, ...]
    const char *p = buf;
    uint8_t idx = 0;
    while (idx < MAX_MAINT_ITEMS) {
      const char *start = strchr(p, '{');
      if (!start) break;
      const char *end = strchr(start, '}');
      if (!end) break;
      auto extract_str = [&](const char *key) -> std::string {
        const char *k = strstr(start, key);
        if (!k || k >= end) return "";
        k += strlen(key);
        const char *q = strchr(k, '"');
        return (q && q < end) ? std::string(k, q) : "";
      };
      auto extract_num = [&](const char *key) -> float {
        const char *k = strstr(start, key);
        if (!k || k >= end) return 0;
        return strtof(k + strlen(key), nullptr);
      };
      std::string name = extract_str("\"n\":\"");
      if (!name.empty()) this->maint_items_[idx].name = name;
      float iv = extract_num("\"i\":");
      if (iv > 0) this->maint_items_[idx].interval_hours = (uint16_t)iv;
      this->maint_items_[idx].last_reset_hours = extract_num("\"r\":");
      idx++;
      p = end + 1;
    }
    delete[] buf;
    ESP_LOGI(TAG, "Loaded maintenance config for %u items", idx);
  }
  nvs_close(handle);
}

void SmartgenHSC941Web::save_maintenance_config_() {
  nvs_handle_t handle;
  if (nvs_open(NVS_MAINT_NS, NVS_READWRITE, &handle) != ESP_OK) {
    ESP_LOGE(TAG, "Failed to open NVS for maintenance write");
    return;
  }
  std::string json;
  json.reserve(512);
  json += '[';
  for (uint8_t i = 0; i < MAX_MAINT_ITEMS; i++) {
    if (i > 0) json += ',';
    const auto &m = this->maint_items_[i];
    json += "{\"n\":\"";
    json += m.name;
    json += "\",\"i\":";
    json += std::to_string(m.interval_hours);
    json += ",\"r\":";
    char fb[16];
    snprintf(fb, sizeof(fb), "%.1f", m.last_reset_hours);
    json += fb;
    json += '}';
  }
  json += ']';
  nvs_set_str(handle, NVS_MAINT_KEY, json.c_str());
  nvs_commit(handle);
  nvs_close(handle);
  ESP_LOGI(TAG, "Saved maintenance config");
}

// ============================================================
//  Fuel Estimator — NVS-backed
// ============================================================
static const char *NVS_FUEL_NS = "genset_fuel";
static const char *NVS_FUEL_KEY = "fill_hrs";

void SmartgenHSC941Web::load_fuel_config_() {
  if (this->tank_size_liters_ <= 0) return;  // Not configured
  nvs_handle_t handle;
  if (nvs_open(NVS_FUEL_NS, NVS_READONLY, &handle) != ESP_OK) return;
  size_t len = 0;
  if (nvs_get_str(handle, NVS_FUEL_KEY, nullptr, &len) == ESP_OK && len > 0) {
    char buf[32];
    nvs_get_str(handle, NVS_FUEL_KEY, buf, &len);
    this->last_fill_hours_ = strtof(buf, nullptr);
    ESP_LOGI(TAG, "Fuel: last fill at %.1f hours", this->last_fill_hours_);
  }
  nvs_close(handle);
}

void SmartgenHSC941Web::save_fuel_config_() {
  nvs_handle_t handle;
  if (nvs_open(NVS_FUEL_NS, NVS_READWRITE, &handle) != ESP_OK) {
    ESP_LOGE(TAG, "Failed to open NVS for fuel write");
    return;
  }
  char buf[32];
  snprintf(buf, sizeof(buf), "%.1f", this->last_fill_hours_);
  nvs_set_str(handle, NVS_FUEL_KEY, buf);
  nvs_commit(handle);
  nvs_close(handle);
}

// ============================================================
//  Runtime History — SPIFFS-backed daily totals
// ============================================================
static const char *RUNTIME_HIST_PATH = "/eventlog/runtime.dat";
static const uint8_t MAX_RUNTIME_DAYS = 30;

void SmartgenHSC941Web::load_runtime_history_() {
  if (!this->spiffs_mounted_) return;
  FILE *f = fopen(RUNTIME_HIST_PATH, "r");
  if (!f) return;
  char line[32];
  while (fgets(line, sizeof(line), f)) {
    char *tab = strchr(line, '\t');
    if (!tab) continue;
    *tab = '\0';
    RuntimeDay rd;
    strncpy(rd.date, line, sizeof(rd.date) - 1);
    rd.date[sizeof(rd.date) - 1] = '\0';
    rd.hours = strtof(tab + 1, nullptr);
    this->runtime_history_.push_back(rd);
  }
  fclose(f);
  // Trim to max
  while (this->runtime_history_.size() > MAX_RUNTIME_DAYS) {
    this->runtime_history_.erase(this->runtime_history_.begin());
  }
  ESP_LOGI(TAG, "Loaded %u runtime history entries", (unsigned)this->runtime_history_.size());
}

std::vector<RuntimeDay> SmartgenHSC941Web::get_runtime_history_copy() {
  if (this->data_mutex_) xSemaphoreTake(this->data_mutex_, portMAX_DELAY);
  std::vector<RuntimeDay> copy = this->runtime_history_;
  if (this->data_mutex_) xSemaphoreGive(this->data_mutex_);
  return copy;
}

void SmartgenHSC941Web::save_runtime_day_(const char *date, float hours) {
  if (!this->spiffs_mounted_) return;
  // Guard runtime_history_ — written here on the main loop, read on the HTTP task.
  if (this->data_mutex_) xSemaphoreTake(this->data_mutex_, portMAX_DELAY);
  // Check if last entry is same date — update it
  if (!this->runtime_history_.empty()) {
    auto &last = this->runtime_history_.back();
    if (strcmp(last.date, date) == 0) {
      last.hours = hours;
      // Rewrite entire file
      FILE *f = fopen(RUNTIME_HIST_PATH, "w");
      if (f) {
        for (const auto &rd : this->runtime_history_) {
          fprintf(f, "%s\t%.2f\n", rd.date, rd.hours);
        }
        fclose(f);
      }
      if (this->data_mutex_) xSemaphoreGive(this->data_mutex_);
      return;
    }
  }
  // New day
  RuntimeDay rd;
  strncpy(rd.date, date, sizeof(rd.date) - 1);
  rd.date[sizeof(rd.date) - 1] = '\0';
  rd.hours = hours;
  this->runtime_history_.push_back(rd);
  while (this->runtime_history_.size() > MAX_RUNTIME_DAYS) {
    this->runtime_history_.erase(this->runtime_history_.begin());
  }
  // Rewrite file
  FILE *f = fopen(RUNTIME_HIST_PATH, "w");
  if (f) {
    for (const auto &entry : this->runtime_history_) {
      fprintf(f, "%s\t%.2f\n", entry.date, entry.hours);
    }
    fclose(f);
  }
  if (this->data_mutex_) xSemaphoreGive(this->data_mutex_);
}

void SmartgenHSC941Web::check_runtime_history_() {
  if (!this->controller_ || !this->controller_->is_connected()) return;
  auto *hrs_sensor = this->controller_->get_total_hours_sensor();
  if (!hrs_sensor || !hrs_sensor->has_state()) return;
  float total_hrs = hrs_sensor->state;

  time_t now_t = time(nullptr);
  if (now_t < 1704067200) return;  // Time not synced
  struct tm *tm = localtime(&now_t);
  if (!tm) return;

  uint8_t today = tm->tm_mday;
  char date_str[11];
  strftime(date_str, sizeof(date_str), "%Y-%m-%d", tm);

  if (this->prev_hist_day_ == 255) {
    // First check after boot — just record baseline
    this->prev_total_hours_ = total_hrs;
    this->prev_hist_day_ = today;
    return;
  }

  // Compute today's runtime delta
  float delta = total_hrs - this->prev_total_hours_;
  if (delta < 0) delta = 0;

  // Save/update today's entry
  if (delta > 0.01f || today != this->prev_hist_day_) {
    this->save_runtime_day_(date_str, delta);
  }

  if (today != this->prev_hist_day_) {
    // New day — reset baseline
    this->prev_total_hours_ = total_hrs;
    this->prev_hist_day_ = today;
  }
}

// ============================================================
//  Exercise scheduler logic
// ============================================================

// Timeout for engine to reach running RPM after start command (90 seconds
// covers typical 3-attempt crank cycle on HSC941)
static const uint32_t CRANK_TIMEOUT_MS = 90000;
// Time to wait after opening transfer switch before sending stop (ms)
static const uint32_t COOLDOWN_DELAY_MS = 15000;
// Time to wait after stop command for engine to spin down (ms)
static const uint32_t STOP_WAIT_MS = 30000;
// Time to display FAILED state before auto-clearing to IDLE (ms)
static const uint32_t FAIL_DISPLAY_MS = 60000;

uint32_t SmartgenHSC941Web::get_exercise_remaining_sec() const {
  if (this->exercise_state_ != ExerciseState::RUNNING) return 0;
  uint32_t elapsed_ms = millis() - this->exercise_run_start_;
  uint32_t total_ms = this->exercise_cfg_.duration_min * 60U * 1000U;
  if (elapsed_ms >= total_ms) return 0;
  return (total_ms - elapsed_ms) / 1000;
}

void SmartgenHSC941Web::check_exercise_schedule_() {
  if (!this->exercise_cfg_.enabled) return;
  // Needs a current reading: the "engine already running" guard below is
  // meaningless on stale or missing data.
  if (!this->controller_ || !this->controller_->has_fresh_data()) return;

  time_t now_t = time(nullptr);
  if (now_t < 1704067200) return;  // Time not synced yet (before 2024-01-01)
  struct tm *now_tm = localtime(&now_t);
  if (!now_tm) return;

  uint8_t wday = now_tm->tm_wday;  // 0=Sun
  uint8_t hour = now_tm->tm_hour;
  uint8_t minute = now_tm->tm_min;

  // Reset trigger guard on new day
  if (wday != this->exercise_last_trigger_day_) {
    this->exercise_triggered_today_ = false;
    this->exercise_last_trigger_day_ = wday;
  }

  if (this->exercise_triggered_today_) return;

  // Don't start if engine is already running (e.g. power outage auto-start)
  if (this->controller_->is_engine_running()) return;

  // Check if schedule matches
  bool day_match = (this->exercise_cfg_.day == 7) || (this->exercise_cfg_.day == wday);
  if (day_match && hour == this->exercise_cfg_.hour && minute == this->exercise_cfg_.minute) {
    this->exercise_triggered_today_ = true;
    ESP_LOGI(TAG, "Exercise schedule triggered!");
    this->start_exercise_();
  }
}

void SmartgenHSC941Web::start_exercise_() {
  if (this->exercise_state_ != ExerciseState::IDLE) return;
  if (!this->controller_) return;

  ESP_LOGI(TAG, "Starting exercise: %u minutes, load_transfer=%s",
           this->exercise_cfg_.duration_min,
           this->exercise_cfg_.load_transfer ? "yes" : "no");

  char ex_msg[64];
  snprintf(ex_msg, sizeof(ex_msg), "Exercise started (%u min, xfer=%s)",
           this->exercise_cfg_.duration_min,
           this->exercise_cfg_.load_transfer ? "on" : "off");
  this->log_event(ex_msg);

  this->exercise_fail_reason_.clear();
  this->exercise_start_cmd_sent_ = false;
  this->exercise_aborting_ = false;

  // Switch to manual mode first. The exercise state machine advances off the
  // main loop and gates on sensor state (RPM, shutdown flags), not on the write
  // result, so queue the write non-blocking. (Reached from the main-loop
  // scheduler and from the manual-trigger HTTP handler, whose response does not
  // depend on the write result either.)
  this->controller_->queue_coil_write(4, true);  // Manual mode
  this->exercise_state_ = ExerciseState::STARTING;
  this->exercise_phase_start_ = millis();

  // Record last run timestamp
  time_t now_t = time(nullptr);
  struct tm *now_tm = localtime(&now_t);
  if (now_tm) {
    char ts[32];
    strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M", now_tm);
    this->exercise_last_run_ = ts;
  }
}

void SmartgenHSC941Web::exercise_step_() {
  if (!this->controller_) {
    this->exercise_state_ = ExerciseState::IDLE;
    return;
  }

  // Every active phase below decides from the controller's readings and acts
  // by queueing coil writes. With the link down the readings are stale and the
  // writes are lost, so carrying on would end with "Exercise complete" while
  // the engine is still running in manual mode with nothing left to stop it.
  const bool active = this->exercise_state_ == ExerciseState::STARTING ||
                      this->exercise_state_ == ExerciseState::RUNNING ||
                      this->exercise_state_ == ExerciseState::COOLDOWN ||
                      this->exercise_state_ == ExerciseState::STOPPING;
  if (active && !this->controller_->is_online()) {
    ESP_LOGW(TAG, "Exercise: controller link lost (%s), holding until it returns",
             this->controller_->get_link_error_text());
    this->log_event("Exercise interrupted: communication lost");
    this->exercise_fail_reason_ = "Communication lost";
    this->exercise_state_ = ExerciseState::COMMS_LOST;
    this->exercise_phase_start_ = millis();
    return;
  }
  // A missed poll or two is not a lost link yet, but the readings are not
  // current either: wait for the next good poll before deciding anything.
  if (active && !this->controller_->has_fresh_data())
    return;

  uint32_t phase_elapsed = millis() - this->exercise_phase_start_;

  switch (this->exercise_state_) {

    case ExerciseState::STARTING: {
      // After 3s delay (for manual mode to register), send start command once
      if (!this->exercise_start_cmd_sent_ && phase_elapsed > 3000) {
        this->controller_->queue_coil_write(0, true);  // Start engine
        this->exercise_start_cmd_sent_ = true;
        ESP_LOGI(TAG, "Exercise: start command sent, waiting for engine RPM...");
      }

      // Check for crank failure shutdown
      if (this->exercise_start_cmd_sent_ && this->controller_->is_crank_failure()) {
        ESP_LOGW(TAG, "Exercise: CRANK FAILURE detected, aborting");
        this->log_event("Exercise FAILED: crank failure");
        this->exercise_fail_reason_ = "Crank failure";
        this->exercise_state_ = ExerciseState::FAILED;
        this->exercise_phase_start_ = millis();
        // Try to return to safe state
        this->controller_->queue_coil_write(1, true);  // Stop
        this->controller_->queue_coil_write(3, true);  // Auto mode
        break;
      }

      // Check for any shutdown condition
      if (this->exercise_start_cmd_sent_ && this->controller_->is_any_shutdown()) {
        ESP_LOGW(TAG, "Exercise: SHUTDOWN detected during start, aborting");
        this->log_event("Exercise FAILED: shutdown during start");
        this->exercise_fail_reason_ = "Shutdown during start";
        this->exercise_state_ = ExerciseState::FAILED;
        this->exercise_phase_start_ = millis();
        this->controller_->queue_coil_write(3, true);  // Auto mode
        break;
      }

      // Check if engine is actually running (RPM > threshold)
      if (this->exercise_start_cmd_sent_ && this->controller_->is_engine_running()) {
        ESP_LOGI(TAG, "Exercise: engine running at %.0f RPM, starting %u min timer",
                 this->controller_->get_engine_rpm(), this->exercise_cfg_.duration_min);
        this->log_event("Exercise: engine running");
        this->exercise_state_ = ExerciseState::RUNNING;
        this->exercise_run_start_ = millis();
        this->exercise_phase_start_ = millis();

        // Optionally close transfer switch
        if (this->exercise_cfg_.load_transfer) {
          this->controller_->queue_coil_write(6, true);  // Gen switch on
          ESP_LOGI(TAG, "Exercise: transfer switch closed");
        }
        break;
      }

      // Timeout — engine never reached running RPM
      if (phase_elapsed > CRANK_TIMEOUT_MS) {
        ESP_LOGW(TAG, "Exercise: engine failed to start within %u seconds, aborting",
                 CRANK_TIMEOUT_MS / 1000);
        this->log_event("Exercise FAILED: start timeout (no RPM)");
        this->exercise_fail_reason_ = "Start timeout (no RPM)";
        this->exercise_state_ = ExerciseState::FAILED;
        this->exercise_phase_start_ = millis();
        this->controller_->queue_coil_write(1, true);  // Stop
        this->controller_->queue_coil_write(3, true);  // Auto mode
      }
      break;
    }

    case ExerciseState::RUNNING: {
      // Monitor for unexpected shutdown while running
      if (this->controller_->is_any_shutdown()) {
        ESP_LOGW(TAG, "Exercise: SHUTDOWN detected during run, aborting");
        this->log_event("Exercise FAILED: shutdown during run");
        this->exercise_fail_reason_ = "Shutdown during run";
        this->exercise_state_ = ExerciseState::FAILED;
        this->exercise_phase_start_ = millis();
        if (this->exercise_cfg_.load_transfer) {
          this->controller_->queue_coil_write(5, true);  // Gen switch off
        }
        this->controller_->queue_coil_write(3, true);  // Auto mode
        break;
      }

      // Monitor for engine stall (RPM dropped to zero unexpectedly)
      if (!this->controller_->is_engine_running()) {
        ESP_LOGW(TAG, "Exercise: engine stalled (RPM=%.0f), aborting",
                 this->controller_->get_engine_rpm());
        this->log_event("Exercise FAILED: engine stalled");
        this->exercise_fail_reason_ = "Engine stalled";
        this->exercise_state_ = ExerciseState::FAILED;
        this->exercise_phase_start_ = millis();
        if (this->exercise_cfg_.load_transfer) {
          this->controller_->queue_coil_write(5, true);  // Gen switch off
        }
        this->controller_->queue_coil_write(3, true);  // Auto mode
        break;
      }

      // Check if duration has elapsed
      uint32_t run_elapsed = millis() - this->exercise_run_start_;
      uint32_t duration_ms = this->exercise_cfg_.duration_min * 60U * 1000U;
      if (run_elapsed >= duration_ms) {
        ESP_LOGI(TAG, "Exercise: duration complete, beginning cooldown");
        // Open transfer switch first if it was closed
        if (this->exercise_cfg_.load_transfer) {
          this->controller_->queue_coil_write(5, true);  // Gen switch off
          ESP_LOGI(TAG, "Exercise: transfer switch opened");
        }
        this->exercise_state_ = ExerciseState::COOLDOWN;
        this->exercise_phase_start_ = millis();
      }
      break;
    }

    case ExerciseState::COOLDOWN:
      // Wait for transfer switch to open before stopping engine
      if (phase_elapsed > COOLDOWN_DELAY_MS) {
        this->controller_->queue_coil_write(1, true);  // Stop engine
        this->exercise_state_ = ExerciseState::STOPPING;
        this->exercise_phase_start_ = millis();
        ESP_LOGI(TAG, "Exercise: stop command sent, waiting for engine to stop");
      }
      break;

    case ExerciseState::STOPPING:
      // Wait for engine to actually stop (RPM = 0) or timeout
      if (!this->controller_->is_engine_running() || phase_elapsed > STOP_WAIT_MS) {
        if (this->controller_->is_engine_running()) {
          ESP_LOGW(TAG, "Exercise: engine still running after stop timeout, forcing auto mode");
        }
        this->controller_->queue_coil_write(3, true);  // Auto mode
        if (this->exercise_aborting_) {
          this->exercise_aborting_ = false;
          this->exercise_state_ = ExerciseState::FAILED;
          this->exercise_phase_start_ = millis();
          this->log_event("Exercise FAILED: communication lost (engine stopped, auto mode)");
          ESP_LOGW(TAG, "Exercise: aborted after comms loss, returned to auto mode");
        } else {
          this->exercise_state_ = ExerciseState::IDLE;
          this->log_event("Exercise complete");
          ESP_LOGI(TAG, "Exercise: complete, returned to auto mode");
        }
      }
      break;

    case ExerciseState::COMMS_LOST:
      // Stay here for as long as it takes: this state is the only thing that
      // still remembers the engine was started by us. Once a fresh poll is in,
      // run the normal shutdown (open the transfer switch, wait, stop, auto).
      if (this->controller_->has_fresh_data()) {
        ESP_LOGW(TAG, "Exercise: controller link restored, shutting the exercise down");
        this->log_event("Exercise: link restored, stopping engine");
        if (this->exercise_cfg_.load_transfer) {
          this->controller_->queue_coil_write(5, true);  // Gen switch off
        }
        this->exercise_aborting_ = true;
        this->exercise_state_ = ExerciseState::COOLDOWN;
        this->exercise_phase_start_ = millis();
      }
      break;

    case ExerciseState::FAILED:
      // Display failure for a while then auto-clear
      if (phase_elapsed > FAIL_DISPLAY_MS) {
        ESP_LOGI(TAG, "Exercise: clearing failure state");
        this->exercise_state_ = ExerciseState::IDLE;
      }
      break;

    case ExerciseState::IDLE:
      break;
  }
}

void SmartgenHSC941Web::stop_exercise_() {
  if (this->exercise_state_ == ExerciseState::IDLE ||
      this->exercise_state_ == ExerciseState::FAILED) return;
  // With the link down the stop cannot be delivered. Keep waiting in
  // COMMS_LOST, which stops the engine as soon as the controller is back.
  if (this->exercise_state_ == ExerciseState::COMMS_LOST) return;
  if (this->controller_ && !this->controller_->is_online()) {
    this->log_event("Exercise stop requested: controller offline");
    this->exercise_fail_reason_ = "Communication lost";
    this->exercise_state_ = ExerciseState::COMMS_LOST;
    this->exercise_phase_start_ = millis();
    return;
  }
  ESP_LOGW(TAG, "Exercise manually stopped");
  this->log_event("Exercise manually stopped");

  if (this->controller_) {
    // Open transfer switch if it was closed during RUNNING
    if (this->exercise_cfg_.load_transfer &&
        (this->exercise_state_ == ExerciseState::RUNNING)) {
      this->controller_->write_coil(5, true);  // Gen switch off
    }
    this->controller_->write_coil(1, true);  // Stop engine
    this->controller_->write_coil(3, true);  // Auto mode
  }
  this->exercise_aborting_ = false;
  this->exercise_state_ = ExerciseState::IDLE;
}

// ============================================================
//  HTTP Server start / stop
// ============================================================

void SmartgenHSC941Web::start_server_() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = this->port_;
  config.ctrl_port = this->port_ + 32768;  // control port offset
  config.stack_size = 8192;
  config.max_uri_handlers = 24;
  config.max_open_sockets = 4;
  config.lru_purge_enable = true;

  esp_err_t err = httpd_start(&this->server_, &config);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Failed to start HTTP server on port %u: %s", this->port_, esp_err_to_name(err));
    this->mark_failed();
    return;
  }
  ESP_LOGI(TAG, "HTTP server started on port %u", this->port_);

  // Register URI handlers
  httpd_uri_t root_uri = {
      .uri = "/",
      .method = HTTP_GET,
      .handler = SmartgenHSC941Web::handle_root_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &root_uri);

  httpd_uri_t status_uri = {
      .uri = "/api/status",
      .method = HTTP_GET,
      .handler = SmartgenHSC941Web::handle_api_status_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &status_uri);

  httpd_uri_t command_uri = {
      .uri = "/api/command",
      .method = HTTP_POST,
      .handler = SmartgenHSC941Web::handle_api_command_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &command_uri);

  httpd_uri_t relay_uri = {
      .uri = "/api/relay",
      .method = HTTP_POST,
      .handler = SmartgenHSC941Web::handle_api_relay_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &relay_uri);

  httpd_uri_t exercise_get_uri = {
      .uri = "/api/exercise",
      .method = HTTP_GET,
      .handler = SmartgenHSC941Web::handle_api_exercise_get_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &exercise_get_uri);

  httpd_uri_t exercise_post_uri = {
      .uri = "/api/exercise",
      .method = HTTP_POST,
      .handler = SmartgenHSC941Web::handle_api_exercise_post_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &exercise_post_uri);

  httpd_uri_t thermostat_get_uri = {
      .uri = "/api/thermostat",
      .method = HTTP_GET,
      .handler = SmartgenHSC941Web::handle_api_thermostat_get_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &thermostat_get_uri);

  httpd_uri_t thermostat_post_uri = {
      .uri = "/api/thermostat",
      .method = HTTP_POST,
      .handler = SmartgenHSC941Web::handle_api_thermostat_post_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &thermostat_post_uri);

  httpd_uri_t eventlog_get_uri = {
      .uri = "/api/eventlog",
      .method = HTTP_GET,
      .handler = SmartgenHSC941Web::handle_api_eventlog_get_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &eventlog_get_uri);

  httpd_uri_t eventlog_post_uri = {
      .uri = "/api/eventlog",
      .method = HTTP_POST,
      .handler = SmartgenHSC941Web::handle_api_eventlog_post_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &eventlog_post_uri);

  // Manifest (PWA)
  httpd_uri_t manifest_uri = {
      .uri = "/manifest.json",
      .method = HTTP_GET,
      .handler = SmartgenHSC941Web::handle_manifest_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &manifest_uri);

  // Maintenance
  httpd_uri_t maint_get_uri = {
      .uri = "/api/maintenance",
      .method = HTTP_GET,
      .handler = SmartgenHSC941Web::handle_api_maintenance_get_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &maint_get_uri);

  httpd_uri_t maint_post_uri = {
      .uri = "/api/maintenance",
      .method = HTTP_POST,
      .handler = SmartgenHSC941Web::handle_api_maintenance_post_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &maint_post_uri);

  // Fuel
  httpd_uri_t fuel_get_uri = {
      .uri = "/api/fuel",
      .method = HTTP_GET,
      .handler = SmartgenHSC941Web::handle_api_fuel_get_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &fuel_get_uri);

  httpd_uri_t fuel_post_uri = {
      .uri = "/api/fuel",
      .method = HTTP_POST,
      .handler = SmartgenHSC941Web::handle_api_fuel_post_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &fuel_post_uri);

  // Runtime History
  httpd_uri_t runtime_hist_uri = {
      .uri = "/api/runtime_history",
      .method = HTTP_GET,
      .handler = SmartgenHSC941Web::handle_api_runtime_history_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &runtime_hist_uri);

  // Battery voltage history
  httpd_uri_t batt_hist_uri = {
      .uri = "/api/battery_history",
      .method = HTTP_GET,
      .handler = SmartgenHSC941Web::handle_api_battery_history_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &batt_hist_uri);

  // Buzzer
  httpd_uri_t buzzer_post_uri = {
      .uri = "/api/buzzer",
      .method = HTTP_POST,
      .handler = SmartgenHSC941Web::handle_api_buzzer_post_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &buzzer_post_uri);

  // Battery chargers: hold and current limit (see components/genset_charger)
  httpd_uri_t charger_post_uri = {
      .uri = "/api/charger",
      .method = HTTP_POST,
      .handler = SmartgenHSC941Web::handle_api_charger_post_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &charger_post_uri);

  // Controller config (read-only, on-demand)
  httpd_uri_t config_get_uri = {
      .uri = "/api/config",
      .method = HTTP_GET,
      .handler = SmartgenHSC941Web::handle_api_config_get_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &config_get_uri);

  // Change one controller setting (refused unless allow_settings_write is set)
  httpd_uri_t config_post_uri = {
      .uri = "/api/config",
      .method = HTTP_POST,
      .handler = SmartgenHSC941Web::handle_api_config_post_,
      .user_ctx = this,
  };
  httpd_register_uri_handler(this->server_, &config_post_uri);
}

void SmartgenHSC941Web::stop_server_() {
  if (this->server_) {
    httpd_stop(this->server_);
    this->server_ = nullptr;
  }
}

// ============================================================
//  Request handlers
// ============================================================

esp_err_t SmartgenHSC941Web::handle_root_(httpd_req_t *req) {
  auto *self = static_cast<SmartgenHSC941Web *>(req->user_ctx);
  httpd_resp_set_type(req, "text/html");
  httpd_resp_set_hdr(req, "Cache-Control", "no-store, no-cache, must-revalidate");
  // Inject YAML-configured PIN code before </head> if set
  if (self && !self->pin_code_.empty()) {
    const char *head_end = strstr(DASHBOARD_HTML, "</head>");
    if (head_end) {
      httpd_resp_send_chunk(req, DASHBOARD_HTML, head_end - DASHBOARD_HTML);
      char inject[64];
      snprintf(inject, sizeof(inject), "<script>var cfgPin='%s';</script>", self->pin_code_.c_str());
      httpd_resp_send_chunk(req, inject, strlen(inject));
      httpd_resp_send_chunk(req, head_end, strlen(head_end));
      return httpd_resp_send_chunk(req, nullptr, 0);
    }
  }
  return httpd_resp_send(req, DASHBOARD_HTML, strlen(DASHBOARD_HTML));
}

esp_err_t SmartgenHSC941Web::handle_api_status_(httpd_req_t *req) {
  auto *self = static_cast<SmartgenHSC941Web *>(req->user_ctx);
  if (!self || !self->controller_) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Controller not available");
    return ESP_FAIL;
  }

  // Build JSON using std::string – with SPIRAM_USE_MALLOC enabled on ESP32-S3
  // the internal buffer is allocated from PSRAM for large allocations, conserving IRAM/DRAM
  std::string json;
  json.reserve(6144);
  self->controller_->build_status_json(json);

  // Append ambient temperature if configured (strip closing '}' and re-close)
  if (self->ambient_temp_ != nullptr) {
    if (!json.empty() && json.back() == '}') json.pop_back();
    json += ",\"ambient_temp\":";
    if (self->ambient_temp_->has_state() && !std::isnan(self->ambient_temp_->state)) {
      char buf[16];
      snprintf(buf, sizeof(buf), "%.1f", self->ambient_temp_->state);
      json += buf;
    } else {
      json += "null";
    }
    json += ",\"ambient_temp_name\":\"";
    json += self->ambient_temp_name_;
    json += "\"";
    json += '}';
  }

  // Append ambient humidity if configured
  if (self->ambient_humidity_ != nullptr) {
    if (!json.empty() && json.back() == '}') json.pop_back();
    json += ",\"ambient_humidity\":";
    if (self->ambient_humidity_->has_state() && !std::isnan(self->ambient_humidity_->state)) {
      char buf[16];
      snprintf(buf, sizeof(buf), "%.1f", self->ambient_humidity_->state);
      json += buf;
    } else {
      json += "null";
    }
    json += ",\"ambient_humidity_name\":\"";
    json += self->ambient_humidity_name_;
    json += "\"";
    json += '}';
  }

  // Append single_phase flag
  if (self->single_phase_) {
    if (!json.empty() && json.back() == '}') json.pop_back();
    json += ",\"single_phase\":true}";
  }

  // Append relay states if any configured
  {
    bool has_any = false;
    for (uint8_t i = 0; i < MAX_RELAYS; i++) {
      if (self->relays_[i].sw != nullptr) { has_any = true; break; }
    }
    if (has_any) {
      if (!json.empty() && json.back() == '}') json.pop_back();
      json += ",\"relays\":[";
      bool first = true;
      for (uint8_t i = 0; i < MAX_RELAYS; i++) {
        if (self->relays_[i].sw == nullptr) continue;
        if (!first) json += ',';
        first = false;
        json += "{\"idx\":";
        json += std::to_string(i);
        json += ",\"name\":\"";
        // Escape relay name for JSON safety
        for (char c : self->relays_[i].name) {
          if (c == '"') json += "\\\"";
          else if (c == '\\') json += "\\\\";
          else json += c;
        }
        json += "\",\"state\":";
        json += self->relays_[i].sw->state ? "true" : "false";
        json += '}';
      }
      json += "]}";
    }
  }

  // Append language
  if (self->language_ != "en") {
    if (!json.empty() && json.back() == '}') json.pop_back();
    json += ",\"language\":\"";
    json += self->language_;
    json += "\"}";
  }

  // Append mains sensor state
  if (self->mains_sensor_ != nullptr) {
    if (!json.empty() && json.back() == '}') json.pop_back();
    json += ",\"mains_ok\":";
    json += self->mains_sensor_->state ? "true" : "false";
    json += '}';
  }

  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
  return httpd_resp_send(req, json.c_str(), json.size());
}

esp_err_t SmartgenHSC941Web::handle_api_command_(httpd_req_t *req) {
  auto *self = static_cast<SmartgenHSC941Web *>(req->user_ctx);
  if (!self || !self->controller_) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Controller not available");
    return ESP_FAIL;
  }

  // Read POST body
  int content_len = req->content_len;
  if (content_len <= 0 || content_len > 256) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid request body");
    return ESP_FAIL;
  }

  char body[257];
  int received = httpd_req_recv(req, body, content_len);
  if (received <= 0) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Failed to read body");
    return ESP_FAIL;
  }
  body[received] = '\0';

  // Simple JSON parse for {"coil": N}
  // Find "coil" key and parse the integer value
  const char *coil_key = strstr(body, "\"coil\"");
  if (!coil_key) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Missing 'coil' field");
    return ESP_FAIL;
  }
  const char *colon = strchr(coil_key, ':');
  if (!colon) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid JSON");
    return ESP_FAIL;
  }
  int coil = atoi(colon + 1);

  // Validate coil address: only allow known control coils
  bool valid = (coil == 0 || coil == 1 || coil == 3 || coil == 4 ||
                coil == 5 || coil == 6 || coil == 7);
  if (!valid) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid coil address");
    return ESP_FAIL;
  }

  bool ok = self->controller_->write_coil(static_cast<uint16_t>(coil), true);

  // Log the command event
  if (ok) {
    const char *cmd_name = "Unknown";
    switch (coil) {
      case 0: cmd_name = "Start"; break;
      case 1: cmd_name = "Stop"; break;
      case 3: cmd_name = "Auto mode"; break;
      case 4: cmd_name = "Manual mode"; break;
      case 5: cmd_name = "Transfer open"; break;
      case 6: cmd_name = "Transfer close"; break;
      case 7: cmd_name = "Fault reset"; break;
    }
    char evt[48];
    snprintf(evt, sizeof(evt), "Command: %s", cmd_name);
    self->log_event(evt);
  }

  httpd_resp_set_type(req, "application/json");
  if (ok) {
    const char *resp = R"({"ok":true})";
    return httpd_resp_send(req, resp, strlen(resp));
  }
  // Say why: a dead link and a controller that refused the write need
  // different responses from the person at the screen.
  char resp[128];
  if (self->controller_->is_connected()) {
    snprintf(resp, sizeof(resp), "{\"ok\":false,\"error\":\"the controller did not accept it\"}");
  } else {
    snprintf(resp, sizeof(resp), "{\"ok\":false,\"error\":\"controller offline (%s)\"}",
             self->controller_->get_link_error_text());
  }
  return httpd_resp_send(req, resp, strlen(resp));
}

esp_err_t SmartgenHSC941Web::handle_api_relay_(httpd_req_t *req) {
  auto *self = static_cast<SmartgenHSC941Web *>(req->user_ctx);
  if (!self) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Not available");
    return ESP_FAIL;
  }

  // Read POST body
  int content_len = req->content_len;
  if (content_len <= 0 || content_len > 256) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid request body");
    return ESP_FAIL;
  }

  char body[257];
  int received = httpd_req_recv(req, body, content_len);
  if (received <= 0) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Failed to read body");
    return ESP_FAIL;
  }
  body[received] = '\0';

  // Parse {"relay":N,"state":true/false}
  const char *relay_key = strstr(body, "\"relay\"");
  if (!relay_key) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Missing 'relay' field");
    return ESP_FAIL;
  }
  const char *rcolon = strchr(relay_key, ':');
  if (!rcolon) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid JSON");
    return ESP_FAIL;
  }
  int idx = atoi(rcolon + 1);
  if (idx < 0 || idx >= MAX_RELAYS || self->relays_[idx].sw == nullptr) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid relay index");
    return ESP_FAIL;
  }

  const char *state_key = strstr(body, "\"state\"");
  bool turn_on = false;
  if (state_key) {
    const char *scolon = strchr(state_key, ':');
    if (scolon) {
      // Skip whitespace
      const char *p = scolon + 1;
      while (*p == ' ') p++;
      turn_on = (*p == 't' || *p == 'T' || *p == '1');
    }
  }

  if (turn_on) {
    self->relays_[idx].sw->turn_on();
  } else {
    self->relays_[idx].sw->turn_off();
  }

  httpd_resp_set_type(req, "application/json");
  const char *resp = R"({"ok":true})";
  return httpd_resp_send(req, resp, strlen(resp));
}

// ============================================================
//  Exercise API handlers
// ============================================================

esp_err_t SmartgenHSC941Web::handle_api_exercise_get_(httpd_req_t *req) {
  auto *self = static_cast<SmartgenHSC941Web *>(req->user_ctx);
  if (!self) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Not available");
    return ESP_FAIL;
  }

  const auto &cfg = self->get_exercise_config();
  auto state = self->get_exercise_state();
  uint32_t remain = self->get_exercise_remaining_sec();
  const char *state_str = "idle";
  switch (state) {
    case ExerciseState::STARTING: state_str = "starting"; break;
    case ExerciseState::RUNNING:  state_str = "running"; break;
    case ExerciseState::COOLDOWN: state_str = "cooldown"; break;
    case ExerciseState::STOPPING: state_str = "stopping"; break;
    case ExerciseState::FAILED:   state_str = "failed"; break;
    case ExerciseState::COMMS_LOST: state_str = "comms_lost"; break;
    default: break;
  }

  char json[512];
  snprintf(json, sizeof(json),
    "{\"enabled\":%s,\"day\":%u,\"hour\":%u,\"minute\":%u,\"duration\":%u,"
    "\"load_transfer\":%s,\"state\":\"%s\",\"remaining\":%u,\"last_run\":\"%s\","
    "\"fail_reason\":\"%s\"}",
    cfg.enabled ? "true" : "false",
    cfg.day, cfg.hour, cfg.minute, cfg.duration_min,
    cfg.load_transfer ? "true" : "false",
    state_str, remain,
    self->get_exercise_last_run().c_str(),
    self->get_exercise_fail_reason().c_str());

  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
  return httpd_resp_send(req, json, strlen(json));
}

esp_err_t SmartgenHSC941Web::handle_api_exercise_post_(httpd_req_t *req) {
  auto *self = static_cast<SmartgenHSC941Web *>(req->user_ctx);
  if (!self) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Not available");
    return ESP_FAIL;
  }

  int content_len = req->content_len;
  if (content_len <= 0 || content_len > 512) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid request body");
    return ESP_FAIL;
  }

  char body[513];
  int received = httpd_req_recv(req, body, content_len);
  if (received <= 0) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Failed to read body");
    return ESP_FAIL;
  }
  body[received] = '\0';

  // Check for "action":"stop" to abort a running exercise
  if (strstr(body, "\"action\"") != nullptr && strstr(body, "\"stop\"") != nullptr) {
    self->stop_exercise_();
    httpd_resp_set_type(req, "application/json");
    const char *r = self->get_exercise_state() == ExerciseState::COMMS_LOST
                        ? R"({"ok":false,"error":"Controller offline - engine will be stopped when it is back"})"
                        : R"({"ok":true,"msg":"Exercise stopped"})";
    return httpd_resp_send(req, r, strlen(r));
  }

  // Check for "action":"start" to manually trigger exercise now
  if (strstr(body, "\"action\"") != nullptr && strstr(body, "\"start\"") != nullptr) {
    if (self->get_exercise_state() != ExerciseState::IDLE) {
      httpd_resp_set_type(req, "application/json");
      const char *r = R"({"ok":false,"error":"Exercise already running"})";
      return httpd_resp_send(req, r, strlen(r));
    }
    // Same guards as the scheduler: an exercise run ends by opening the
    // transfer switch and stopping the engine, which must not happen to a
    // generator that is already running for another reason (e.g. an outage).
    if (self->controller_ == nullptr || !self->controller_->has_fresh_data() ||
        self->controller_->is_engine_running()) {
      httpd_resp_set_type(req, "application/json");
      const char *r = (self->controller_ != nullptr && self->controller_->has_fresh_data())
                          ? R"({"ok":false,"error":"Engine is already running"})"
                          : R"({"ok":false,"error":"Controller not connected"})";
      return httpd_resp_send(req, r, strlen(r));
    }
    self->start_exercise_();
    httpd_resp_set_type(req, "application/json");
    const char *r = R"({"ok":true,"msg":"Exercise started"})";
    return httpd_resp_send(req, r, strlen(r));
  }

  // Otherwise parse config update
  auto find_int = [&](const char *key) -> int {
    const char *p = strstr(body, key);
    if (!p) return -1;
    p = strchr(p, ':');
    if (!p) return -1;
    return atoi(p + 1);
  };

  self->exercise_cfg_.enabled = (strstr(body, "\"enabled\":true") != nullptr);
  int v;
  if ((v = find_int("\"day\"")) >= 0 && v <= 7) self->exercise_cfg_.day = v;
  if ((v = find_int("\"hour\"")) >= 0 && v < 24) self->exercise_cfg_.hour = v;
  if ((v = find_int("\"minute\"")) >= 0 && v < 60) self->exercise_cfg_.minute = v;
  if ((v = find_int("\"duration\"")) >= 0 && v > 0 && v <= 120) self->exercise_cfg_.duration_min = v;
  self->exercise_cfg_.load_transfer = (strstr(body, "\"load_transfer\":true") != nullptr);

  self->save_exercise_config_();
  self->log_event(self->exercise_cfg_.enabled
    ? "Exercise config saved (enabled)"
    : "Exercise config saved (disabled)");

  // Reset trigger guard so schedule re-evaluates
  self->exercise_triggered_today_ = false;

  httpd_resp_set_type(req, "application/json");
  const char *r = R"({"ok":true,"msg":"Config saved"})";
  return httpd_resp_send(req, r, strlen(r));
}

// ============================================================
//  Thermostat API handlers
// ============================================================

esp_err_t SmartgenHSC941Web::handle_api_thermostat_get_(httpd_req_t *req) {
  auto *self = static_cast<SmartgenHSC941Web *>(req->user_ctx);
  if (!self) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Not available");
    return ESP_FAIL;
  }

  const auto &thermostats = self->get_thermostats();
  const auto &relays = self->get_relays();

  std::string json;
  json.reserve(1024);
  json += "{\"relays\":[";
  bool first = true;
  for (uint8_t i = 0; i < MAX_RELAYS; i++) {
    if (relays[i].sw == nullptr) continue;
    if (!first) json += ',';
    first = false;
    json += "{\"idx\":";
    json += std::to_string(i);
    json += ",\"name\":\"";
    for (char c : relays[i].name) {
      if (c == '"') json += "\\\"";
      else if (c == '\\') json += "\\\\";
      else json += c;
    }
    json += "\",\"enabled\":";
    json += thermostats[i].enabled ? "true" : "false";
    json += ",\"sensor\":\"";
    json += thermostats[i].sensor_key;
    json += "\",\"on_below\":";
    char fbuf[16];
    snprintf(fbuf, sizeof(fbuf), "%.1f", thermostats[i].on_below);
    json += fbuf;
    json += ",\"off_above\":";
    snprintf(fbuf, sizeof(fbuf), "%.1f", thermostats[i].off_above);
    json += fbuf;
    // Include current sensor reading and relay state
    json += ",\"reading\":";
    if (!thermostats[i].sensor_key.empty()) {
      float v = self->get_sensor_value_by_key_(thermostats[i].sensor_key);
      if (std::isnan(v)) {
        json += "null";
      } else {
        snprintf(fbuf, sizeof(fbuf), "%.1f", v);
        json += fbuf;
      }
    } else {
      json += "null";
    }
    json += ",\"relay_on\":";
    json += relays[i].sw->state ? "true" : "false";
    json += '}';
  }
  json += "],\"sensors\":[";
  // Available sensor options
  json += "{\"key\":\"water_temp\",\"label\":\"Water Temp\"}";
  json += ",{\"key\":\"aux1\",\"label\":\"Aux Sensor 1\"}";
  if (self->get_ambient_temp() != nullptr) {
    json += ",{\"key\":\"ambient_temp\",\"label\":\"";
    json += self->get_ambient_temp_name();
    json += "\"}";
  }
  json += "]}";

  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
  return httpd_resp_send(req, json.c_str(), json.size());
}

esp_err_t SmartgenHSC941Web::handle_api_thermostat_post_(httpd_req_t *req) {
  auto *self = static_cast<SmartgenHSC941Web *>(req->user_ctx);
  if (!self) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Not available");
    return ESP_FAIL;
  }

  int content_len = req->content_len;
  if (content_len <= 0 || content_len > 2048) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid request body");
    return ESP_FAIL;
  }

  char *body = new char[content_len + 1];
  int received = httpd_req_recv(req, body, content_len);
  if (received <= 0) {
    delete[] body;
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Failed to read body");
    return ESP_FAIL;
  }
  body[received] = '\0';

  // Parse array of relay thermostat configs:
  // [{"idx":0,"enabled":true,"sensor":"water_temp","on_below":5.0,"off_above":10.0}, ...]
  const char *p = body;
  while (true) {
    const char *start = strchr(p, '{');
    if (!start) break;
    const char *end = strchr(start, '}');
    if (!end) break;

    // Extract idx
    const char *idx_p = strstr(start, "\"idx\":");
    if (!idx_p || idx_p >= end) { p = end + 1; continue; }
    int idx = atoi(idx_p + 6);
    if (idx < 0 || idx >= MAX_RELAYS) { p = end + 1; continue; }

    // enabled
    // enabled — only look inside this object; an unbounded strstr() would
    // pick up a later relay's flag.
    const char *en_p = strstr(start, "\"enabled\":true");
    self->relay_thermostats_[idx].enabled = (en_p && en_p < end);

    // sensor key
    const char *sk = strstr(start, "\"sensor\":\"");
    if (sk && sk < end) {
      sk += 10;
      const char *sq = strchr(sk, '"');
      if (sq && sq <= end) {
        self->relay_thermostats_[idx].sensor_key = std::string(sk, sq - sk);
      }
    } else {
      self->relay_thermostats_[idx].sensor_key = "";
    }

    // on_below
    // on_below / off_above — accept only a finite pair with on_below below
    // off_above. An inverted pair makes the relay toggle on every thermostat
    // step, and NaN/Inf would break the JSON this endpoint returns.
    float on_below = self->relay_thermostats_[idx].on_below;
    float off_above = self->relay_thermostats_[idx].off_above;
    const char *onp = strstr(start, "\"on_below\":");
    if (onp && onp < end) on_below = strtof(onp + 11, nullptr);
    const char *offp = strstr(start, "\"off_above\":");
    if (offp && offp < end) off_above = strtof(offp + 12, nullptr);
    if (std::isfinite(on_below) && std::isfinite(off_above) && on_below < off_above) {
      self->relay_thermostats_[idx].on_below = on_below;
      self->relay_thermostats_[idx].off_above = off_above;
    } else {
      ESP_LOGW(TAG, "Thermostat %d: ignoring thresholds (on_below must be below off_above)", idx);
      self->relay_thermostats_[idx].enabled = false;
    }

    p = end + 1;
  }

  delete[] body;
  self->save_thermostat_config_();
  self->log_event("Thermostat config saved");

  httpd_resp_set_type(req, "application/json");
  const char *r = R"({"ok":true,"msg":"Thermostat config saved"})";
  return httpd_resp_send(req, r, strlen(r));
}

// ============================================================
//  Event log API handlers
// ============================================================

esp_err_t SmartgenHSC941Web::handle_api_eventlog_get_(httpd_req_t *req) {
  auto *self = static_cast<SmartgenHSC941Web *>(req->user_ctx);
  if (!self) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Not available");
    return ESP_FAIL;
  }

  // Copy out under the lock, then build the response from the copy so the
  // (slow) chunked send never holds the mutex or races the writers.
  std::vector<EventEntry> log = self->get_event_log_copy();

  // Build JSON: {"events":[{"ts":123456,"time":"2026-03-02 18:30","msg":"..."},...]
  // Newest first. Use chunked encoding to avoid huge single buffer.
  httpd_resp_set_type(req, "application/json");

  httpd_resp_sendstr_chunk(req, "{\"events\":[");

  char buf[256];
  bool first = true;
  // Iterate in reverse (newest first)
  for (int i = static_cast<int>(log.size()) - 1; i >= 0; i--) {
    const auto &e = log[i];
    struct tm *tm_info = localtime(&e.timestamp);
    char time_str[20] = "?";
    if (tm_info) {
      strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", tm_info);
    }

    // Escape any quotes in message
    std::string escaped_msg;
    escaped_msg.reserve(e.message.size());
    for (char c : e.message) {
      if (c == '"') escaped_msg += "\\\"";
      else if (c == '\\') escaped_msg += "\\\\";
      else escaped_msg += c;
    }

    int len = snprintf(buf, sizeof(buf),
      "%s{\"ts\":%ld,\"time\":\"%s\",\"msg\":\"%s\"}",
      first ? "" : ",",
      (long)e.timestamp, time_str, escaped_msg.c_str());
    first = false;

    if (len > 0 && len < (int)sizeof(buf)) {
      httpd_resp_sendstr_chunk(req, buf);
    }
  }

  httpd_resp_sendstr_chunk(req, "]}");
  httpd_resp_sendstr_chunk(req, nullptr);  // End chunked
  return ESP_OK;
}

esp_err_t SmartgenHSC941Web::handle_api_eventlog_post_(httpd_req_t *req) {
  auto *self = static_cast<SmartgenHSC941Web *>(req->user_ctx);
  if (!self) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Not available");
    return ESP_FAIL;
  }

  int content_len = req->content_len;
  if (content_len <= 0 || content_len > 256) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid request body");
    return ESP_FAIL;
  }

  char body[257];
  int received = httpd_req_recv(req, body, content_len);
  if (received <= 0) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Failed to read body");
    return ESP_FAIL;
  }
  body[received] = '\0';

  // Parse action: {"action":"clear"}
  if (strstr(body, "\"clear\"")) {
    // clear_event_log_file_() clears event_log_ under data_mutex_.
    self->clear_event_log_file_();
    self->log_event("Event log cleared");
    ESP_LOGI(TAG, "Event log cleared by user");
  }

  httpd_resp_set_type(req, "application/json");
  const char *r = R"({"ok":true})";
  return httpd_resp_send(req, r, strlen(r));
}

// ============================================================
//  PWA Manifest handler
// ============================================================

esp_err_t SmartgenHSC941Web::handle_manifest_(httpd_req_t *req) {
  static const char MANIFEST[] = R"({"name":"HSC941 Genset Controller","short_name":"Genset","display":"standalone","background_color":"#0c0e14","theme_color":"#0c0e14","start_url":"/","icons":[]})";
  httpd_resp_set_type(req, "application/json");
  return httpd_resp_send(req, MANIFEST, strlen(MANIFEST));
}

// ============================================================
//  Maintenance API handlers
// ============================================================

esp_err_t SmartgenHSC941Web::handle_api_maintenance_get_(httpd_req_t *req) {
  auto *self = static_cast<SmartgenHSC941Web *>(req->user_ctx);
  if (!self) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Not available");
    return ESP_FAIL;
  }

  float total_hrs = 0;
  if (self->controller_) {
    auto *s = self->controller_->get_total_hours_sensor();
    if (s && s->has_state()) total_hrs = s->state;
  }

  std::string json;
  json.reserve(512);
  char fb[16];
  snprintf(fb, sizeof(fb), "%.1f", total_hrs);
  json += "{\"total_hours\":";
  json += fb;
  json += ",\"items\":[";
  const auto &items = self->get_maint_items();
  for (uint8_t i = 0; i < MAX_MAINT_ITEMS; i++) {
    if (i > 0) json += ',';
    json += "{\"name\":\"";
    json += items[i].name;
    json += "\",\"interval\":";
    json += std::to_string(items[i].interval_hours);
    json += ",\"reset\":";
    snprintf(fb, sizeof(fb), "%.1f", items[i].last_reset_hours);
    json += fb;
    json += '}';
  }
  json += "]}";

  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
  return httpd_resp_send(req, json.c_str(), json.size());
}

esp_err_t SmartgenHSC941Web::handle_api_maintenance_post_(httpd_req_t *req) {
  auto *self = static_cast<SmartgenHSC941Web *>(req->user_ctx);
  if (!self) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Not available");
    return ESP_FAIL;
  }

  int content_len = req->content_len;
  if (content_len <= 0 || content_len > 1024) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid request body");
    return ESP_FAIL;
  }
  char *body = new char[content_len + 1];
  int received = httpd_req_recv(req, body, content_len);
  if (received <= 0) {
    delete[] body;
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Failed to read body");
    return ESP_FAIL;
  }
  body[received] = '\0';

  // Parse {"action":"reset","index":N}
  // (Import bodies carry a "reset" field per item, so rule import out first.)
  if (strstr(body, "\"import\"") == nullptr && strstr(body, "\"reset\"")) {
    const char *idx_p = strstr(body, "\"index\":");
    if (idx_p) {
      int idx = atoi(idx_p + 8);
      if (idx >= 0 && idx < MAX_MAINT_ITEMS) {
        // Without a real hours reading, storing 0 would show the item as
        // overdue by the engine's whole life.
        auto *hs = self->controller_ ? self->controller_->get_total_hours_sensor() : nullptr;
        if (hs == nullptr || !hs->has_state() || std::isnan(hs->state)) {
          delete[] body;
          httpd_resp_set_type(req, "application/json");
          const char *r = R"({"ok":false,"error":"Engine hours not available yet"})";
          return httpd_resp_send(req, r, strlen(r));
        }
        float total_hrs = hs->state;
        self->maint_items_[idx].last_reset_hours = total_hrs;
        self->save_maintenance_config_();
        char msg[64];
        snprintf(msg, sizeof(msg), "Maintenance reset: %s at %.0fh",
                 self->maint_items_[idx].name.c_str(), total_hrs);
        self->log_event(msg);
      }
    }
  }
  // Parse {"action":"update","index":N,"interval":V}
  else if (strstr(body, "\"update\"")) {
    const char *idx_p = strstr(body, "\"index\":");
    const char *iv_p = strstr(body, "\"interval\":");
    if (idx_p && iv_p) {
      int idx = atoi(idx_p + 8);
      int iv = atoi(iv_p + 11);
      if (idx >= 0 && idx < MAX_MAINT_ITEMS && iv > 0 && iv <= 9999) {
        self->maint_items_[idx].interval_hours = (uint16_t) iv;
        self->save_maintenance_config_();
        ESP_LOGI(TAG, "Maintenance interval updated: %s = %dh",
                 self->maint_items_[idx].name.c_str(), iv);
      }
    }
  }
  // Parse {"action":"import","items":[{"name":...,"interval":...,"reset":...}]}
  else if (strstr(body, "\"import\"")) {
    const char *p = strstr(body, "\"items\"");
    if (p) {
      uint8_t idx = 0;
      const char *cur = p;
      while (idx < MAX_MAINT_ITEMS) {
        const char *start = strchr(cur, '{');
        if (!start) break;
        const char *end = strchr(start, '}');
        if (!end) break;
        // Extract "name":"..."
        const char *nk = strstr(start, "\"name\":\"");
        if (nk && nk < end) {
          nk += 8;
          const char *nq = strchr(nk, '"');
          if (nq && nq < end) {
            self->maint_items_[idx].name = std::string(nk, nq);
          }
        }
        // Extract "interval":N
        const char *ik = strstr(start, "\"interval\":");
        if (ik && ik < end) {
          int iv = atoi(ik + 11);
          if (iv > 0 && iv <= 9999) self->maint_items_[idx].interval_hours = (uint16_t) iv;
        }
        // Extract "reset":N
        const char *rk = strstr(start, "\"reset\":");
        if (rk && rk < end) {
          self->maint_items_[idx].last_reset_hours = strtof(rk + 8, nullptr);
        }
        idx++;
        cur = end + 1;
      }
      self->save_maintenance_config_();
      ESP_LOGI(TAG, "Maintenance config imported (%u items)", idx);
    }
  }

  delete[] body;
  httpd_resp_set_type(req, "application/json");
  const char *r = R"({"ok":true})";
  return httpd_resp_send(req, r, strlen(r));
}

// ============================================================
//  Fuel API handlers
// ============================================================

esp_err_t SmartgenHSC941Web::handle_api_fuel_get_(httpd_req_t *req) {
  auto *self = static_cast<SmartgenHSC941Web *>(req->user_ctx);
  if (!self) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Not available");
    return ESP_FAIL;
  }

  const auto &ftype = self->get_fuel_type();
  const auto &funit = self->get_fuel_unit();
  const char *vol_unit = (funit == "gph") ? "gal" : "L";
  const char *rate_unit = (funit == "gph") ? "gph" : "lph";

  // Get current load percentage for burn rate interpolation
  float load_pct = 0;
  bool engine_on = false;
  if (self->controller_) {
    auto *load_s = self->controller_->get_output_load_percent_sensor();
    if (load_s && load_s->has_state() && !std::isnan(load_s->state)) {
      load_pct = load_s->state;
      if (load_pct < 0) load_pct = 0;
      if (load_pct > 100) load_pct = 100;
    }
    // Check if engine is running (engine_running_status > 0 means running)
    auto *eng_s = self->controller_->get_engine_running_status_sensor();
    if (eng_s && eng_s->has_state() && eng_s->state > 0) engine_on = true;
  }

  float rate_idle = self->get_burn_rate_idle();
  float rate_full = self->get_burn_rate_full();
  bool has_rates = (rate_idle > 0 || rate_full > 0);
  // Effective burn rate: linear interpolation idle→full by load%
  float eff_rate = 0;
  if (has_rates && engine_on) {
    eff_rate = rate_idle + (rate_full - rate_idle) * (load_pct / 100.0f);
  } else if (has_rates) {
    eff_rate = rate_idle;  // Engine off — show idle rate
  }

  // Mode 1: Real fuel level sensor (e.g. Mopeka propane sensor → percentage)
  auto *fuel_sens = self->get_fuel_level_sensor();
  if (fuel_sens && fuel_sens->has_state() && !std::isnan(fuel_sens->state)) {
    float pct = fuel_sens->state;
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    float tank = self->get_tank_size();
    float remain = (tank > 0) ? tank * pct / 100.0f : 0;
    float est_hours = (eff_rate > 0 && remain > 0) ? remain / eff_rate : 0;

    char json[512];
    snprintf(json, sizeof(json),
      "{\"sensor\":true,\"fuel_type\":\"%s\",\"vol_unit\":\"%s\",\"rate_unit\":\"%s\","
      "\"tank_size\":%.1f,\"rate_idle\":%.2f,\"rate_full\":%.2f,\"eff_rate\":%.2f,\"load\":%.0f,"
      "\"pct\":%.1f,\"remain\":%.1f,\"est_hours\":%.1f}",
      ftype.c_str(), vol_unit, rate_unit, tank, rate_idle, rate_full, eff_rate, load_pct,
      pct, remain, est_hours);

    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
    return httpd_resp_send(req, json, strlen(json));
  }

  // Mode 2: Burn-rate estimation (fallback)
  float tank = self->get_tank_size();
  if (tank <= 0 || !has_rates) {
    // Check if we have a fuel sensor configured but it hasn't reported yet
    if (fuel_sens) {
      char wjson[256];
      snprintf(wjson, sizeof(wjson),
        "{\"sensor\":true,\"fuel_type\":\"%s\",\"vol_unit\":\"%s\",\"rate_unit\":\"%s\",\"tank_size\":0,\"pct\":0,\"waiting\":true}",
        ftype.c_str(), vol_unit, rate_unit);
      httpd_resp_set_type(req, "application/json");
      return httpd_resp_send(req, wjson, strlen(wjson));
    }
    const char *r = R"({"tank_size":0})";
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, r, strlen(r));
  }

  // For estimation mode, use average of idle+full as a rough rate for consumed calc
  float avg_rate = (rate_idle + rate_full) / 2.0f;
  if (avg_rate <= 0) avg_rate = rate_idle > 0 ? rate_idle : rate_full;

  float total_hrs = 0;
  if (self->controller_) {
    auto *s = self->controller_->get_total_hours_sensor();
    if (s && s->has_state()) total_hrs = s->state;
  }

  float consumed = (total_hrs - self->get_last_fill_hours()) * avg_rate;
  if (consumed < 0) consumed = 0;
  float remain = tank - consumed;
  if (remain < 0) remain = 0;
  float pct = (remain / tank) * 100.0f;
  float est_hours = (eff_rate > 0) ? remain / eff_rate : (avg_rate > 0 ? remain / avg_rate : 0);

  char json[512];
  snprintf(json, sizeof(json),
    "{\"fuel_type\":\"%s\",\"vol_unit\":\"%s\",\"rate_unit\":\"%s\","
    "\"tank_size\":%.1f,\"rate_idle\":%.2f,\"rate_full\":%.2f,\"eff_rate\":%.2f,\"load\":%.0f,"
    "\"pct\":%.1f,\"remain\":%.1f,\"est_hours\":%.1f,\"consumed\":%.1f}",
    ftype.c_str(), vol_unit, rate_unit, tank, rate_idle, rate_full, eff_rate, load_pct,
    pct, remain, est_hours, consumed);

  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
  return httpd_resp_send(req, json, strlen(json));
}

esp_err_t SmartgenHSC941Web::handle_api_fuel_post_(httpd_req_t *req) {
  auto *self = static_cast<SmartgenHSC941Web *>(req->user_ctx);
  if (!self) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Not available");
    return ESP_FAIL;
  }

  int content_len = req->content_len;
  if (content_len <= 0 || content_len > 256) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid request body");
    return ESP_FAIL;
  }
  char body[257];
  int received = httpd_req_recv(req, body, content_len);
  if (received <= 0) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Failed to read body");
    return ESP_FAIL;
  }
  body[received] = '\0';

  if (strstr(body, "\"fill\"")) {
    // Without a real hours reading, storing 0 would show the tank as empty.
    auto *hs = self->controller_ ? self->controller_->get_total_hours_sensor() : nullptr;
    if (hs == nullptr || !hs->has_state() || std::isnan(hs->state)) {
      httpd_resp_set_type(req, "application/json");
      const char *r = R"({"ok":false,"error":"Engine hours not available yet"})";
      return httpd_resp_send(req, r, strlen(r));
    }
    self->last_fill_hours_ = hs->state;
    self->save_fuel_config_();
    self->log_event("Fuel tank marked as filled");
  }

  httpd_resp_set_type(req, "application/json");
  const char *r = R"({"ok":true})";
  return httpd_resp_send(req, r, strlen(r));
}

// ============================================================
//  Battery voltage sampling & API
// ============================================================

void SmartgenHSC941Web::sample_battery_voltage_() {
  if (!this->controller_) return;
  auto *sens = this->controller_->get_battery_voltage_sensor();
  if (!sens || !sens->has_state()) return;
  float v = sens->state;
  if (v <= 0 || std::isnan(v)) return;

  // Guard the buffers — written here on the main loop, read on the HTTP task.
  if (this->data_mutex_) xSemaphoreTake(this->data_mutex_, portMAX_DELAY);
  // Push into circular buffer
  this->batt_hist_buf_[this->batt_hist_head_] = v;
  this->batt_hist_head_ = (this->batt_hist_head_ + 1) % BATT_HIST_SIZE;
  if (this->batt_hist_count_ < BATT_HIST_SIZE)
    this->batt_hist_count_++;

  // Update 24h running stats
  if (v < this->batt_24h_min_) this->batt_24h_min_ = v;
  if (v > this->batt_24h_max_) this->batt_24h_max_ = v;
  this->batt_24h_sum_ += v;
  this->batt_24h_count_++;
  if (this->data_mutex_) xSemaphoreGive(this->data_mutex_);
}

esp_err_t SmartgenHSC941Web::handle_api_battery_history_(httpd_req_t *req) {
  auto *self = static_cast<SmartgenHSC941Web *>(req->user_ctx);
  if (!self) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Not available");
    return ESP_FAIL;
  }

  std::string json;
  json.reserve(2048);
  json += "{\"samples\":[";

  // Guard the buffers — read here on the HTTP task, written on the main loop.
  if (self->data_mutex_) xSemaphoreTake(self->data_mutex_, portMAX_DELAY);
  size_t n = self->batt_hist_count_;
  if (n > 0) {
    // Read oldest to newest from the circular buffer
    size_t start = (self->batt_hist_head_ + BATT_HIST_SIZE - n) % BATT_HIST_SIZE;
    for (size_t i = 0; i < n; i++) {
      if (i > 0) json += ',';
      char fb[16];
      snprintf(fb, sizeof(fb), "%.2f", self->batt_hist_buf_[(start + i) % BATT_HIST_SIZE]);
      json += fb;
    }
  }

  json += "],\"min\":";
  char fb[16];
  if (self->batt_24h_count_ > 0) {
    snprintf(fb, sizeof(fb), "%.2f", self->batt_24h_min_);
    json += fb;
    json += ",\"max\":";
    snprintf(fb, sizeof(fb), "%.2f", self->batt_24h_max_);
    json += fb;
    json += ",\"avg\":";
    snprintf(fb, sizeof(fb), "%.2f", (float)(self->batt_24h_sum_ / self->batt_24h_count_));
    json += fb;
  } else {
    json += "0,\"max\":0,\"avg\":0";
  }
  json += ",\"count\":";
  char cb[12];
  snprintf(cb, sizeof(cb), "%u", (unsigned)self->batt_24h_count_);
  json += cb;
  json += '}';
  if (self->data_mutex_) xSemaphoreGive(self->data_mutex_);

  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
  return httpd_resp_send(req, json.c_str(), json.size());
}

// ============================================================
//  Runtime History API handler
// ============================================================

esp_err_t SmartgenHSC941Web::handle_api_runtime_history_(httpd_req_t *req) {
  auto *self = static_cast<SmartgenHSC941Web *>(req->user_ctx);
  if (!self) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Not available");
    return ESP_FAIL;
  }

  std::vector<RuntimeDay> hist = self->get_runtime_history_copy();
  std::string json;
  json.reserve(512);
  json += "{\"days\":[";
  for (size_t i = 0; i < hist.size(); i++) {
    if (i > 0) json += ',';
    char fb[16];
    snprintf(fb, sizeof(fb), "%.2f", hist[i].hours);
    json += "{\"d\":\"";
    json += hist[i].date;
    json += "\",\"h\":";
    json += fb;
    json += '}';
  }
  json += "]}";

  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
  return httpd_resp_send(req, json.c_str(), json.size());
}

// POST /api/charger: {"hold":true|false} or {"limit":<amps per charger>}.
// The chargers belong to another component; it is reached through the hub's
// LoadController, which clamps the limit to its own range.
esp_err_t SmartgenHSC941Web::handle_api_charger_post_(httpd_req_t *req) {
  auto *self = static_cast<SmartgenHSC941Web *>(req->user_ctx);
  httpd_resp_set_type(req, "application/json");
  auto *load = (self && self->controller_) ? self->controller_->get_load_controller() : nullptr;
  if (load == nullptr) {
    httpd_resp_set_status(req, "404 Not Found");
    return httpd_resp_sendstr(req, R"({"ok":false,"error":"no charger"})");
  }
  int content_len = req->content_len;
  if (content_len <= 0 || content_len > 128) {
    httpd_resp_set_status(req, "400 Bad Request");
    return httpd_resp_sendstr(req, R"({"ok":false,"error":"bad request"})");
  }
  char body[129];
  int received = httpd_req_recv(req, body, content_len);
  if (received <= 0) {
    httpd_resp_set_status(req, "400 Bad Request");
    return httpd_resp_sendstr(req, R"({"ok":false,"error":"bad request"})");
  }
  body[received] = '\0';

  if (const char *key = strstr(body, "\"hold\"")) {
    const char *colon = strchr(key, ':');
    const bool on = colon != nullptr && strstr(colon, "true") != nullptr;
    const bool off = colon != nullptr && strstr(colon, "false") != nullptr;
    if (on == off) {
      httpd_resp_set_status(req, "400 Bad Request");
      return httpd_resp_sendstr(req, R"({"ok":false,"error":"bad hold"})");
    }
    load->set_hold(on);
    self->log_event(on ? "Chargers: hold set" : "Chargers: hold released");
  } else if (const char *key = strstr(body, "\"limit\"")) {
    const char *colon = strchr(key, ':');
    char *end = nullptr;
    const float amps = colon != nullptr ? strtof(colon + 1, &end) : NAN;
    if (colon == nullptr || end == colon + 1 || !(amps >= 0.0f && amps <= 1000.0f)) {
      httpd_resp_set_status(req, "400 Bad Request");
      return httpd_resp_sendstr(req, R"({"ok":false,"error":"bad limit"})");
    }
    load->set_limit(amps);
    char evt[48];
    snprintf(evt, sizeof(evt), "Chargers: limit set to %.0f A", amps);
    self->log_event(evt);
  } else {
    httpd_resp_set_status(req, "400 Bad Request");
    return httpd_resp_sendstr(req, R"({"ok":false,"error":"bad request"})");
  }
  return httpd_resp_sendstr(req, R"({"ok":true})");
}

esp_err_t SmartgenHSC941Web::handle_api_buzzer_post_(httpd_req_t *req) {
  auto *self = static_cast<SmartgenHSC941Web *>(req->user_ctx);
  if (!self) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Not available");
    return ESP_FAIL;
  }
  int content_len = req->content_len;
  if (content_len <= 0 || content_len > 256) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid body");
    return ESP_FAIL;
  }
  char body[257];
  int received = httpd_req_recv(req, body, content_len);
  if (received <= 0) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Read error");
    return ESP_FAIL;
  }
  body[received] = '\0';

  bool ok = false;
  if (strstr(body, "\"silence\"")) {
    self->buzzer_stop_();
    self->buzzer_active_ = false;
    self->buzzer_silenced_ = true;
    ok = true;
    self->log_event("Alarm buzzer silenced");
  } else if (strstr(body, "\"test\"")) {
    if (self->buzzer_pin_ >= 0) {
      self->buzzer_start_();
      self->buzzer_active_ = true;
      ok = true;
    }
  } else if (strstr(body, "\"stop\"")) {
    self->buzzer_stop_();
    self->buzzer_active_ = false;
    ok = true;
  }

  httpd_resp_set_type(req, "application/json");
  const char *resp = ok ? R"({"ok":true})" : R"({"ok":false})";
  return httpd_resp_send(req, resp, strlen(resp));
}

// ============================================================
//  /api/config — read controller config registers on demand
// ============================================================
esp_err_t SmartgenHSC941Web::handle_api_config_get_(httpd_req_t *req) {
  auto *self = static_cast<SmartgenHSC941Web *>(req->user_ctx);
  if (!self || !self->controller_) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Not available");
    return ESP_FAIL;
  }
  if (!self->controller_->is_connected()) {
    const char *err = R"({"ok":false,"error":"Controller offline"})";
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, err, strlen(err));
  }

  static const uint16_t CFG_START = 0x0042;
  static const uint16_t CFG_COUNT = 168;
  uint16_t data[CFG_COUNT];

  bool ok = self->controller_->read_config_block(data);

  // Build JSON: {"ok":true,"start":66,"count":168,"data":[v0,v1,...]}
  std::string json;
  json.reserve(2600);
  json += "{\"ok\":";
  json += ok ? "true" : "false";
  if (ok) {
    char num[8];
    snprintf(num, sizeof(num), "%u", CFG_START);
    json += ",\"start\":";
    json += num;
    snprintf(num, sizeof(num), "%u", CFG_COUNT);
    json += ",\"count\":";
    json += num;
    json += ",\"data\":[";
    for (uint16_t i = 0; i < CFG_COUNT; i++) {
      if (i > 0) json += ',';
      json += std::to_string(data[i]);
    }
    json += ']';
    // Which settings POST /api/config accepts, as [address, min, max,
    // dangerous] in raw register units. Sent only when writing is enabled.
    // "danger" says whether a settings PIN is configured at all.
    json += ",\"writable\":";
    json += self->allow_settings_write_ ? "true" : "false";
    json += ",\"danger\":";
    json += self->settings_pin_code_.empty() ? "false" : "true";
    if (self->allow_settings_write_) {
      size_t n = 0;
      const auto *ranges = smartgen_hsc941::SmartgenHSC941::config_ranges(&n);
      json += ",\"rw\":[";
      for (size_t i = 0; i < n; i++) {
        char item[32];
        snprintf(item, sizeof(item), "%s[%u,%u,%u,%u]", i ? "," : "", ranges[i].address, ranges[i].min, ranges[i].max,
                 ranges[i].dangerous ? 1 : 0);
        json += item;
      }
      json += ']';
    }
  }
  json += '}';

  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
  return httpd_resp_send(req, json.c_str(), json.size());
}

// ============================================================
//  POST /api/config — change one controller setting
//  Body: {"addr":<read address>,"value":<raw register value>}
// ============================================================
esp_err_t SmartgenHSC941Web::handle_api_config_post_(httpd_req_t *req) {
  using Hub = smartgen_hsc941::SmartgenHSC941;
  auto *self = static_cast<SmartgenHSC941Web *>(req->user_ctx);
  if (!self || !self->controller_) {
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Not available");
    return ESP_FAIL;
  }
  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
  if (!self->allow_settings_write_) {
    httpd_resp_set_status(req, "403 Forbidden");
    const char *err = R"({"ok":false,"error":"Changing settings is turned off on this device"})";
    return httpd_resp_send(req, err, strlen(err));
  }

  int content_len = req->content_len;
  char body[129];
  if (content_len <= 0 || content_len >= (int) sizeof(body)) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid request body");
    return ESP_FAIL;
  }
  int received = httpd_req_recv(req, body, content_len);
  if (received <= 0) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Failed to read body");
    return ESP_FAIL;
  }
  body[received] = '\0';

  // Both fields must be plain non-negative integers that fit a register.
  long fields[2];
  const char *const keys[2] = {"\"addr\"", "\"value\""};
  for (int i = 0; i < 2; i++) {
    const char *key = strstr(body, keys[i]);
    const char *colon = key ? strchr(key, ':') : nullptr;
    char *end = nullptr;
    fields[i] = colon ? strtol(colon + 1, &end, 10) : -1;
    if (!colon || end == colon + 1 || fields[i] < 0 || fields[i] > 0xFFFF || (*end != ',' && *end != '}' && *end != ' ')) {
      httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Need integer 'addr' and 'value'");
      return ESP_FAIL;
    }
  }
  const uint16_t addr = (uint16_t) fields[0];
  const uint16_t value = (uint16_t) fields[1];

  const char *name = "Setting";
  bool dangerous = false;
  size_t n = 0;
  const auto *ranges = Hub::config_ranges(&n);
  for (size_t i = 0; i < n; i++) {
    if (ranges[i].address == addr) {
      name = ranges[i].name;
      dangerous = ranges[i].dangerous;
    }
  }

  // Dangerous settings need the settings PIN with every request. It is
  // checked here (the page never receives it), and repeated wrong guesses
  // lock these settings for a while.
  if (dangerous) {
    static const uint8_t MAX_PIN_FAILURES = 5;
    static const int64_t PIN_LOCKOUT_US = 5LL * 60 * 1000000;
    const char *err = nullptr;
    const int64_t now_us = esp_timer_get_time();
    if (self->settings_pin_code_.empty()) {
      err = "No settings PIN is configured on this device";
    } else if (now_us < self->settings_pin_locked_until_us_) {
      err = "Too many wrong PINs. Try again in a few minutes";
    } else {
      char pin[10] = "";
      const char *key = strstr(body, "\"pin\"");
      const char *q = key ? strchr(key + 5, '"') : nullptr;
      if (q) {
        size_t len = 0;
        for (q++; *q >= '0' && *q <= '9' && len < sizeof(pin) - 1; q++)
          pin[len++] = *q;
        pin[len] = '\0';
        if (*q != '"')
          pin[0] = '\0';
      }
      if (self->settings_pin_code_ != pin) {
        err = "Wrong settings PIN";
        if (++self->settings_pin_failures_ >= MAX_PIN_FAILURES) {
          self->settings_pin_failures_ = 0;
          self->settings_pin_locked_until_us_ = now_us + PIN_LOCKOUT_US;
          self->log_event("Settings PIN: too many wrong attempts, locked for 5 minutes");
        }
      } else {
        self->settings_pin_failures_ = 0;
      }
    }
    if (err != nullptr) {
      httpd_resp_set_status(req, "403 Forbidden");
      char resp[112];
      int len = snprintf(resp, sizeof(resp), "{\"ok\":false,\"error\":\"%s\"}", err);
      return httpd_resp_send(req, resp, len);
    }
  }

  Hub::ConfigWriteInfo info;
  const Hub::ConfigWriteResult result = self->controller_->write_config_register(addr, value, &info, dangerous);
  char line[96];
  if (result == Hub::CFG_WRITE_OK && info.old_value != value) {
    snprintf(line, sizeof(line), "%s changed: %u to %u (raw)", name, info.old_value, value);
    self->log_event(line);
  } else if (result == Hub::CFG_WRITE_UNVERIFIED) {
    snprintf(line, sizeof(line), "%s: %u sent, not confirmed", name, value);
    self->log_event(line);
  }

  // "value" is what the controller holds now, whenever that is known.
  char resp[192];
  const bool have_value = result == Hub::CFG_WRITE_OK || result == Hub::CFG_WRITE_NOT_APPLIED;
  int len = snprintf(resp, sizeof(resp), "{\"ok\":%s", result == Hub::CFG_WRITE_OK ? "true" : "false");
  if (have_value)
    len += snprintf(resp + len, sizeof(resp) - len, ",\"value\":%u,\"old\":%u,\"echo\":%s", info.read_back,
                    info.old_value, info.echoed ? "true" : "false");
  if (result != Hub::CFG_WRITE_OK)
    len += snprintf(resp + len, sizeof(resp) - len, ",\"error\":\"%s\"", Hub::config_write_result_text(result));
  len += snprintf(resp + len, sizeof(resp) - len, "}");
  return httpd_resp_send(req, resp, len);
}

}  // namespace smartgen_hsc941_web
}  // namespace esphome
