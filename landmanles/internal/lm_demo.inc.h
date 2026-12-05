/* Internal implementation fragment. Include only through landmanles.h. */
/* ============================================================================
 * Section 16 : Built-in demo
 *
 * A complete "dashboard" example showcasing Landmanles's capabilities, also used as a regression test:
 *   - six pages (Overview / Analytics / Devices / Alerts / Settings / Gallery)
 *   - flex layout, cards, tables, form widgets, charts, gauges
 *   - CSS variables, theme switching, transition animations, modals, toasts, scrolling
 *   - simulates mouse and keyboard via lm_input, outputs PNG screenshots frame by frame
 *
 * Build (host side):
 *     gcc -O2 -std=c99 -DLM_DEMO_MAIN -x c landmanles.h -o lm_demo
 *     ./lm_demo
 *
 * Running writes screenshot files such as demo_overview.png. Do not define LM_DEMO_MAIN on bare metal.
 * ==========================================================================*/
#ifdef LM_DEMO_MAIN

/* ---- Page size -------------------------------------------------------- */
#define DEMO_W 1200
#define DEMO_H 800

/* ============================================================================
 * 16.1 Document: HTML structure
 * ==========================================================================*/
static const char* demo_html =
"<html><body>\n"
"<div class='app'>\n"
"  <aside class='sidebar'>\n"
"    <div class='logo'>\n"
"      <div class='logo-badge'><icon name='cpu' color='#ffffff' stroke='2'></icon></div>\n"
"      <div class='logo-text'><span class='logo-title'>Landmanles Studio</span><span class='logo-sub'>bare-metal</span></div>\n"
"    </div>\n"
"    <nav class='nav'>\n"
"      <div class='navitem active' id='n1' data-page='0' onclick='nav'><icon name='home'></icon><span>Overview</span></div>\n"
"      <div class='navitem' id='n2' data-page='1' onclick='nav'><icon name='line-chart'></icon><span>Analytics</span></div>\n"
"      <div class='navitem' id='n3' data-page='2' onclick='nav'><icon name='server'></icon><span>Devices</span></div>\n"
"      <div class='navitem' id='n4' data-page='3' onclick='nav'><icon name='bell'></icon><span>Alerts</span><badge class='nav-badge'>3</badge></div>\n"
"      <div class='navitem' id='n5' data-page='4' onclick='nav'><icon name='settings'></icon><span>Settings</span></div>\n"
"      <div class='navitem' id='n6' data-page='5' onclick='nav'><icon name='layers'></icon><span>Gallery</span></div>\n"
"      <div class='navitem' id='n7' data-page='6' onclick='nav'><icon name='satellite'></icon><span>Mission</span><badge class='nav-badge'>live</badge></div>\n"
"      <div class='navitem' id='n8' data-page='7' onclick='nav'><icon name='compass'></icon><span>Graphics</span></div>\n"
"    </nav>\n"
"    <div class='side-foot'>\n"
"      <avatar>AK</avatar>\n"
"      <div class='who'><span class='who-name'>Alex Kim</span><span class='who-role'>Administrator</span></div>\n"
"    </div>\n"
"  </aside>\n"
"  <main class='main'>\n"
"    <header class='topbar'>\n"
"      <div class='crumb'><span class='muted'>Console</span><span class='slash'>/</span><span id='crumb_current'>Overview</span></div>\n"
"      <div class='tools'>\n"
"        <input id='search' class='search' type='search' placeholder='Search...'>\n"
"        <button id='btn_theme' class='icon-btn' onclick='theme'><icon id='theme_icon' name='moon'></icon></button>\n"
"        <button id='btn_alerts' class='icon-btn' onclick='alerts'><icon name='bell'></icon></button>\n"
"        <button id='btn_refresh' class='primary small-btn' onclick='refresh'>Refresh</button>\n"
"      </div>\n"
"    </header>\n"
"    <section class='hero'>\n"
"      <div class='hero-copy'><h1 id='page_title'>Device Overview</h1><p class='muted' id='page_sub'>Realtime telemetry from 128 edge nodes</p></div>\n"
"      <div class='pill'><span class='dot'></span><span>All systems operational</span></div>\n"
"    </section>\n"
"    <section id='p1' class='page active'>\n"
"      <div class='stats'>\n"
"        <div class='stat' id='stat_devices'>\n"
"          <div class='stat-top'><span class='stat-label'>Devices online</span><icon name='server' color='#6366f1'></icon></div>\n"
"          <div class='stat-value'>128</div>\n"
"          <div class='stat-foot'><badge class='up'>+12%</badge><span class='muted'>vs 1w</span></div>\n"
"        </div>\n"
"        <div class='stat'>\n"
"          <div class='stat-top'><span class='stat-label'>CPU load</span><icon name='cpu' color='#f59e0b'></icon></div>\n"
"          <div class='stat-value'>42%</div>\n"
"          <progress value='42'></progress>\n"
"        </div>\n"
"        <div class='stat'>\n"
"          <div class='stat-top'><span class='stat-label'>Memory</span><icon name='database' color='#10b981'></icon></div>\n"
"          <div class='stat-value'>61%</div>\n"
"          <progress value='61'></progress>\n"
"        </div>\n"
"        <div class='stat'>\n"
"          <div class='stat-top'><span class='stat-label'>Open alerts</span><icon name='warning' color='#ef4444'></icon></div>\n"
"          <div class='stat-value'>3</div>\n"
"          <div class='stat-foot'><badge class='badge-warn'>2 critical</badge></div>\n"
"        </div>\n"
"      </div>\n"
"      <div class='columns'>\n"
"        <div class='card panel'>\n"
"          <div class='panel-head'>\n"
"            <div class='panel-title'><h3 id='chart_title'>Realtime load</h3><p class='muted'>Requests per second</p></div>\n"
"            <div class='tabs'>\n"
"              <button id='tab_live' class='tab active' data-tab='0' onclick='tab'>Live</button>\n"
"              <button id='tab_week' class='tab' data-tab='1' onclick='tab'>Week</button>\n"
"            </div>\n"
"          </div>\n"
"          <chart id='chart' type='area' data='18,26,22,34,30,44,38,52,46,60,54,68'></chart>\n"
"          <div class='legend'>\n"
"            <span class='legend-item'><span class='legend-dot'></span><span>p95 latency</span></span>\n"
"            <span class='legend-item'><span class='legend-dot alt'></span><span>error rate</span></span>\n"
"            <span class='legend-spacer'></span>\n"
"            <span class='muted'>updated 4s ago</span>\n"
"          </div>\n"
"        </div>\n"
"        <div class='card side-panel'>\n"
"          <div class='panel-head'><h3>System health</h3><tag class='tag-ok'>good</tag></div>\n"
"          <div class='gauge-wrap'><gauge id='gauge' value='86'></gauge></div>\n"
"          <div class='metric'><span>CPU temperature</span><span>54 C</span></div>\n"
"          <meter class='mini' value='54' max='100'></meter>\n"
"          <div class='metric'><span>Disk usage</span><span>72%</span></div>\n"
"          <meter class='mini' value='72' max='100'></meter>\n"
"          <div class='metric'><span>Network</span><span>1.2 Gbps</span></div>\n"
"          <meter class='mini' value='38' max='100'></meter>\n"
"          <hr>\n"
"          <div class='metric'><span>Rating</span><rating value='4' max='5'></rating></div>\n"
"        </div>\n"
"      </div>\n"
"      <div class='columns'>\n"
"        <div class='card panel'>\n"
"          <div class='panel-head'><h3>Device list</h3><span class='muted'>top 5 by load</span></div>\n"
"          <div class='table'>\n"
"            <div class='trow thead'><span class='tc c-dev'>Device</span><span class='tc c-region'>Region</span><span class='tc c-load'>Load</span><span class='tc c-status'>Status</span></div>\n"
"            <div class='trow'><span class='tc c-dev mono'>edge-node-01</span><span class='tc c-region'>Shanghai</span><span class='tc c-load'>42%</span><span class='tc c-status'><tag class='tag-ok'>online</tag></span></div>\n"
"            <div class='trow'><span class='tc c-dev mono'>edge-node-04</span><span class='tc c-region'>Tokyo</span><span class='tc c-load'>88%</span><span class='tc c-status'><tag class='tag-warn'>busy</tag></span></div>\n"
"            <div class='trow'><span class='tc c-dev mono'>edge-node-07</span><span class='tc c-region'>Frankfurt</span><span class='tc c-load'>31%</span><span class='tc c-status'><tag class='tag-ok'>online</tag></span></div>\n"
"            <div class='trow'><span class='tc c-dev mono'>edge-node-12</span><span class='tc c-region'>Oregon</span><span class='tc c-load'>12%</span><span class='tc c-status'><tag class='tag-off'>offline</tag></span></div>\n"
"            <div class='trow'><span class='tc c-dev mono'>edge-node-18</span><span class='tc c-region'>Singapore</span><span class='tc c-load'>57%</span><span class='tc c-status'><tag class='tag-ok'>online</tag></span></div>\n"
"          </div>\n"
"        </div>\n"
"        <div class='card form-card'>\n"
"          <div class='panel-head'><h3>Quick control</h3><tag>live</tag></div>\n"
"          <div class='field'><span class='field-label'>Mode</span><select id='mode' class='ctl' onchange='mode_changed'><option>Automatic</option><option>Manual</option><option>Eco</option></select></div>\n"
"          <div class='field'><span class='field-label'>Bright</span><input id='bright' class='range' type='range' value='66' min='0' max='100' oninput='bright_changed'></div>\n"
"          <div class='field'><span class='field-label'>Output</span><span id='bright_label' class='value-pill'>66%</span></div>\n"
"          <div class='field'><span class='field-label'>Notify</span><input id='notify' type='checkbox' checked onchange='notify_changed'></div>\n"
"          <div class='field'><span class='field-label'>Auto</span><switch id='auto_switch' checked onchange='auto_changed'></switch></div>\n"
"          <div class='field'><span class='field-label'>Name</span><input id='dev_name' class='txt' type='text' value='Rack A' placeholder='device name'></div>\n"
"          <div class='actions'>\n"
"            <button id='btn_apply' class='primary' onclick='apply'>Apply</button>\n"
"            <button id='btn_reset' class='ghost' onclick='reset'>Reset</button>\n"
"            <button id='btn_restart' class='danger' onclick='open_restart'>Restart</button>\n"
"          </div>\n"
"          <p class='hint' id='status_text'>Changes apply immediately.</p>\n"
"        </div>\n"
"      </div>\n"
"      <div class='card activity-card'>\n"
"        <div class='panel-head'><h3>Activity</h3><span class='muted'>latest events</span></div>\n"
"        <div id='activity' class='activity'>\n"
"          <div class='activity-row'><span class='activity-dot'></span><span class='activity-text'>Workspace loaded</span><span class='activity-time'>0s</span></div>\n"
"        </div>\n"
"      </div>\n"
"    </section>\n"
"    <section id='p2' class='page'>\n"
"      <div class='columns'>\n"
"        <div class='card panel'>\n"
"          <div class='panel-head'><div><h3>Weekly traffic</h3><p class='muted'>Requests per day</p></div><tag>7 days</tag></div>\n"
"          <chart type='bar' data='62,74,58,90,84,96,72'></chart>\n"
"          <div class='legend'><span class='legend-item'><span class='legend-dot'></span><span>total requests</span></span><span class='legend-spacer'></span><span class='muted'>peak 96k on Friday</span></div>\n"
"        </div>\n"
"        <div class='card side-panel'>\n"
"          <div class='panel-head'><h3>Error budget</h3><tag class='tag-ok'>98.6%</tag></div>\n"
"          <div class='kv'><span>Succeeded</span><span>2,412,908</span></div>\n"
"          <progress value='98'></progress>\n"
"          <div class='kv'><span>Failed</span><span>3,104</span></div>\n"
"          <meter class='mini' value='12' max='100'></meter>\n"
"          <hr>\n"
"          <div class='kv'><span>p50 latency</span><span>24 ms</span></div>\n"
"          <div class='kv'><span>p95 latency</span><span>86 ms</span></div>\n"
"          <div class='kv'><span>p99 latency</span><span>212 ms</span></div>\n"
"        </div>\n"
"      </div>\n"
"      <div class='card'>\n"
"        <div class='panel-head'><h3>Top endpoints</h3><span class='muted'>by request volume</span></div>\n"
"        <div class='endpoint-row'><span class='tc c-dev mono'>/api/v1/telemetry</span><meter class='mini grow' value='92' max='100'></meter><span class='endpoint-pct'>92k</span></div>\n"
"        <div class='endpoint-row'><span class='tc c-dev mono'>/api/v1/devices</span><meter class='mini grow' value='74' max='100'></meter><span class='endpoint-pct'>74k</span></div>\n"
"        <div class='endpoint-row'><span class='tc c-dev mono'>/api/v1/commands</span><meter class='mini grow' value='48' max='100'></meter><span class='endpoint-pct'>48k</span></div>\n"
"        <div class='endpoint-row'><span class='tc c-dev mono'>/api/v1/health</span><meter class='mini grow' value='22' max='100'></meter><span class='endpoint-pct'>22k</span></div>\n"
"      </div>\n"
"    </section>\n"
"    <section id='p3' class='page'>\n"
"      <div class='card devices-card'>\n"
"        <div class='panel-head'>\n"
"          <div><h3>Fleet inventory</h3><p class='muted'>128 nodes across 6 regions</p></div>\n"
"          <div class='filters'>\n"
"            <input class='txt filter-input' type='search' placeholder='Filter by name...'>\n"
"            <select class='ctl filter-select'><option>All regions</option><option>Shanghai</option><option>Tokyo</option><option>Frankfurt</option><option>Oregon</option></select>\n"
"            <button class='ghost'>Export</button>\n"
"          </div>\n"
"        </div>\n"
"        <div class='table scroll-table'>\n"
"          <div class='trow thead'><span class='tc c-dev'>Device</span><span class='tc c-region'>Region</span><span class='tc c-load'>Load</span><span class='tc c-status'>Status</span><span class='tc c-load'>Uptime</span></div>\n"
"          <div class='trow'><span class='tc c-dev mono'>edge-node-01</span><span class='tc c-region'>Shanghai</span><span class='tc c-load'>42%</span><span class='tc c-status'><tag class='tag-ok'>online</tag></span><span class='tc c-load'>99.99%</span></div>\n"
"          <div class='trow'><span class='tc c-dev mono'>edge-node-02</span><span class='tc c-region'>Shanghai</span><span class='tc c-load'>38%</span><span class='tc c-status'><tag class='tag-ok'>online</tag></span><span class='tc c-load'>99.98%</span></div>\n"
"          <div class='trow'><span class='tc c-dev mono'>edge-node-03</span><span class='tc c-region'>Tokyo</span><span class='tc c-load'>66%</span><span class='tc c-status'><tag class='tag-ok'>online</tag></span><span class='tc c-load'>99.95%</span></div>\n"
"          <div class='trow'><span class='tc c-dev mono'>edge-node-04</span><span class='tc c-region'>Tokyo</span><span class='tc c-load'>88%</span><span class='tc c-status'><tag class='tag-warn'>busy</tag></span><span class='tc c-load'>99.90%</span></div>\n"
"          <div class='trow'><span class='tc c-dev mono'>edge-node-05</span><span class='tc c-region'>Frankfurt</span><span class='tc c-load'>27%</span><span class='tc c-status'><tag class='tag-ok'>online</tag></span><span class='tc c-load'>100.0%</span></div>\n"
"          <div class='trow'><span class='tc c-dev mono'>edge-node-06</span><span class='tc c-region'>Frankfurt</span><span class='tc c-load'>51%</span><span class='tc c-status'><tag class='tag-ok'>online</tag></span><span class='tc c-load'>99.97%</span></div>\n"
"          <div class='trow'><span class='tc c-dev mono'>edge-node-07</span><span class='tc c-region'>Frankfurt</span><span class='tc c-load'>31%</span><span class='tc c-status'><tag class='tag-ok'>online</tag></span><span class='tc c-load'>99.99%</span></div>\n"
"          <div class='trow'><span class='tc c-dev mono'>edge-node-08</span><span class='tc c-region'>Oregon</span><span class='tc c-load'>18%</span><span class='tc c-status'><tag class='tag-ok'>online</tag></span><span class='tc c-load'>99.94%</span></div>\n"
"          <div class='trow'><span class='tc c-dev mono'>edge-node-09</span><span class='tc c-region'>Oregon</span><span class='tc c-load'>23%</span><span class='tc c-status'><tag class='tag-ok'>online</tag></span><span class='tc c-load'>99.92%</span></div>\n"
"          <div class='trow'><span class='tc c-dev mono'>edge-node-10</span><span class='tc c-region'>Singapore</span><span class='tc c-load'>61%</span><span class='tc c-status'><tag class='tag-ok'>online</tag></span><span class='tc c-load'>99.96%</span></div>\n"
"          <div class='trow'><span class='tc c-dev mono'>edge-node-11</span><span class='tc c-region'>Singapore</span><span class='tc c-load'>49%</span><span class='tc c-status'><tag class='tag-ok'>online</tag></span><span class='tc c-load'>99.93%</span></div>\n"
"          <div class='trow'><span class='tc c-dev mono'>edge-node-12</span><span class='tc c-region'>Oregon</span><span class='tc c-load'>12%</span><span class='tc c-status'><tag class='tag-off'>offline</tag></span><span class='tc c-load'>97.10%</span></div>\n"
"        </div>\n"
"        <p class='hint'>Wheel over the table scrolls the list (overflow:auto).</p>\n"
"      </div>\n"
"    </section>\n"
"    <section id='p4' class='page'>\n"
"      <div class='alert-card critical'>\n"
"        <div class='alert-icon red'><icon name='error' color='#ef4444'></icon></div>\n"
"        <div class='alert-body'><div class='alert-title'>Node edge-node-04 unreachable</div><p class='muted'>Heartbeat lost 6 minutes ago - Tokyo region</p></div>\n"
"        <span class='alert-time'>6m</span>\n"
"      </div>\n"
"      <div class='alert-card warning'>\n"
"        <div class='alert-icon amber'><icon name='warning' color='#f59e0b'></icon></div>\n"
"        <div class='alert-body'><div class='alert-title'>Disk usage above 72%</div><p class='muted'>edge-node-06 - cleanup recommended</p></div>\n"
"        <span class='alert-time'>24m</span>\n"
"      </div>\n"
"      <div class='alert-card info'>\n"
"        <div class='alert-icon blue'><icon name='info' color='#3b82f6'></icon></div>\n"
"        <div class='alert-body'><div class='alert-title'>Firmware 2.4.1 available</div><p class='muted'>Rolling upgrade ready for 18 nodes</p></div>\n"
"        <span class='alert-time'>1h</span>\n"
"      </div>\n"
"      <div class='alert-card success'>\n"
"        <div class='alert-icon green'><icon name='success' color='#10b981'></icon></div>\n"
"        <div class='alert-body'><div class='alert-title'>edge-node-12 recovered</div><p class='muted'>Automatic failover completed in 42s</p></div>\n"
"        <span class='alert-time'>3h</span>\n"
"      </div>\n"
"      <div class='card'>\n"
"        <div class='panel-head'><h3>Notification rules</h3><tag>4 active</tag></div>\n"
"        <div class='pref'><span>Critical alerts</span><switch checked></switch></div>\n"
"        <div class='pref'><span>Weekly digest</span><switch checked></switch></div>\n"
"        <div class='pref'><span>Maintenance</span><switch></switch></div>\n"
"        <div class='pref'><span>Quiet hours</span><input type='checkbox' checked></div>\n"
"      </div>\n"
"    </section>\n"
"    <section id='p5' class='page'>\n"
"      <div class='columns'>\n"
"        <div class='card panel'>\n"
"          <div class='panel-head'><h3>Profile</h3><tag>workspace</tag></div>\n"
"          <div class='field'><span class='field-label'>Name</span><input id='profile_name' class='txt' type='text' value='Alex Kim'></div>\n"
"          <div class='field'><span class='field-label'>Email</span><input class='txt' type='text' value='alex@Landmanles.dev'></div>\n"
"          <div class='field top'><span class='field-label'>Bio</span><textarea placeholder='Tell us about this deployment'>Edge fleet operator.</textarea></div>\n"
"          <div class='field'><span class='field-label'>Timezone</span><select class='ctl'><option>UTC+08:00 Shanghai</option><option>UTC+09:00 Tokyo</option><option>UTC+01:00 Berlin</option></select></div>\n"
"          <div class='field'><span class='field-label'>Theme</span><div class='radio-row'><label><input id='r_light' type='radio' name='theme_mode'><span>Light</span></label><label><input id='r_dark' type='radio' name='theme_mode' checked><span>Dark</span></label><label><input id='r_auto' type='radio' name='theme_mode'><span>Auto</span></label></div></div>\n"
"        </div>\n"
"        <div class='card side-panel'>\n"
"          <div class='panel-head'><h3>Preferences</h3><spinner></spinner></div>\n"
"          <div class='pref'><span>Email digests</span><switch checked></switch></div>\n"
"          <div class='pref'><span>Notifications</span><switch id='pref_notify' checked></switch></div>\n"
"          <div class='pref'><span>Beta features</span><switch></switch></div>\n"
"          <div class='pref'><span>Usage analytics</span><input type='checkbox' checked></div>\n"
"          <div class='pref'><span>Polling</span><input class='range pref-range' type='range' value='40'></div>\n"
"          <div class='pref'><span>Priority</span><rating value='4' max='5'></rating></div>\n"
"          <hr>\n"
"          <details open><summary>Advanced</summary><p class='muted'>Heap budget 12 MB - layout arena 4 MB</p><div class='kv'><span>Scheduler</span><span>cooperative</span></div><div class='kv'><span>Renderer</span><span>software</span></div></details>\n"
"        </div>\n"
"      </div>\n"
"      <div class='card danger-card'>\n"
"        <div><h3>Danger zone</h3><p class='muted'>Reboot nodes or wipe local caches.</p></div>\n"
"        <div class='actions'><button class='ghost' onclick='open_restart'>Reboot node</button><button class='danger' onclick='wipe'>Wipe cache</button></div>\n"
"      </div>\n"
"    </section>\n"
"    <section id='p6' class='page'>\n"
"      <div class='columns chart-strip'>\n"
"        <div class='card panel chart-card'>\n"
"          <div class='panel-head'><h3>Sparkline</h3><tag>trend</tag></div>\n"
"          <chart id='gal_spark' type='sparkline' data='12,18,15,24,20,31,26,38,34,44' color='#34d399'></chart>\n"
"          <chart type='sparkline' data='40,36,38,30,33,25,28,20,22,14' color='#f87171'></chart>\n"
"        </div>\n"
"        <div class='card panel chart-card'>\n"
"          <div class='panel-head'><h3>Heatmap</h3><tag>grid</tag></div>\n"
"          <chart id='gal_heat' type='heatmap' cols='10' data='2,4,6,9,14,11,7,5,3,2, 3,6,8,12,18,15,10,6,4,3, 5,8,11,16,22,19,13,9,6,4'></chart>\n"
"        </div>\n"
"        <div class='card panel chart-card'>\n"
"          <div class='panel-head'><h3>Radar</h3><tag>spider</tag></div>\n"
"          <chart id='gal_radar' type='radar' data='82,64,74,58,88' labels='Comms,Power,Thermal,Payload,ADCS'></chart>\n"
"        </div>\n"
"        <div class='card panel chart-card'>\n"
"          <div class='panel-head'><h3>Ranking</h3><tag>hbar</tag></div>\n"
"          <chart id='gal_hbar' type='hbar' data='92,78,64,51,40' labels='SAT-01,SAT-02,SAT-03,SAT-04,SAT-05'></chart>\n"
"        </div>\n"
"      </div>\n"
"      <div class='columns'>\n"
"        <div class='card panel'>\n"
"          <div class='panel-head'><h3>Buttons and badges</h3><tag>widgets</tag></div>\n"
"          <div class='gallery-row'><button class='primary'>Primary</button><button>Default</button><button class='ghost'>Ghost</button><button class='danger'>Danger</button><button disabled>Disabled</button></div>\n"
"          <div class='gallery-row'><badge>badge</badge><badge class='up'>+12%</badge><tag class='tag-ok'>online</tag><tag class='tag-warn'>degraded</tag><tag class='tag-off'>offline</tag><kbd>Ctrl</kbd><kbd>K</kbd></div>\n"
"          <div class='gallery-row'><icon name='home'></icon><icon name='star'></icon><icon name='heart'></icon><icon name='bell'></icon><icon name='mail'></icon><icon name='lock'></icon><icon name='eye'></icon><icon name='filter'></icon><icon name='globe'></icon><icon name='zap'></icon><icon name='shield'></icon><icon name='clock'></icon></div>\n"
"          <div class='gallery-row'><icon name='users'></icon><icon name='message'></icon><icon name='flame'></icon><icon name='droplet'></icon><icon name='compass'></icon><icon name='rocket'></icon></div>\n"
"          <div class='gallery-row'><spinner></spinner><avatar>AK</avatar><rating value='3' max='5'></rating><progress value='72'></progress></div>\n"
"        </div>\n"
"        <div class='card side-panel'>\n"
"          <div class='panel-head'><h3>Progress and gauges</h3></div>\n"
"          <div class='metric'><span>CPU</span><span>42%</span></div><progress value='42'></progress>\n"
"          <div class='metric'><span>Memory</span><span>61%</span></div><progress value='61'></progress>\n"
"          <div class='metric'><span>Disk</span><span>72%</span></div><meter class='mini' value='72' max='100'></meter>\n"
"          <div class='gauge-wrap'><gauge value='64'></gauge></div>\n"
"        </div>\n"
"      </div>\n"
"      <div class='card'>\n"
"        <div class='panel-head'><h3>Typography</h3><span class='muted'>8x8 bitmap font, scalable</span></div>\n"
"        <h1>Heading 1</h1><h2>Heading 2</h2><h3>Heading 3</h3>\n"
"        <p>Paragraph text with <b>bold</b>, <i>italic</i>, <code>inline code</code> and a link <a href='#'>example</a>.</p>\n"
"        <ul><li>Software rasterizer with anti-aliased shapes</li><li>Flex and grid layout engines</li><li>CSS variables and transitions</li></ul>\n"
"      </div>\n"
"    </section>\n"
"    <section id='p7' class='page'>\n"
"      <div class='stats'>\n"
"        <div class='stat' id='mission_stat1'>\n"
"          <div class='stat-top'><span class='stat-label'>Active satellites</span><icon name='satellite' color='#6ea8fe'></icon></div>\n"
"          <div class='stat-value'>14</div>\n"
"          <div class='stat-foot'><badge class='up'>+2</badge><span class='muted'>this orbit</span></div>\n"
"        </div>\n"
"        <div class='stat'>\n"
"          <div class='stat-top'><span class='stat-label'>Ground stations</span><icon name='globe' color='#34d399'></icon></div>\n"
"          <div class='stat-value'>6</div>\n"
"          <div class='stat-foot'><tag class='tag-ok'>all linked</tag></div>\n"
"        </div>\n"
"        <div class='stat'>\n"
"          <div class='stat-top'><span class='stat-label'>Throughput</span><icon name='activity' color='#8b5cf6'></icon></div>\n"
"          <div class='stat-value' id='mission_tp'>1.84 Gbps</div>\n"
"          <div class='stat-foot'><badge class='up'>+8%</badge><span class='muted'>peak</span></div>\n"
"        </div>\n"
"        <div class='stat'>\n"
"          <div class='stat-top'><span class='stat-label'>Open alerts</span><icon name='warning' color='#f87171'></icon></div>\n"
"          <div class='stat-value'>2</div>\n"
"          <div class='stat-foot'><badge class='badge-warn'>1 critical</badge></div>\n"
"        </div>\n"
"      </div>\n"
"      <div class='columns'>\n"
"        <div class='card panel'>\n"
"          <div class='panel-head'><div class='panel-title'><h3>Downlink telemetry</h3><p class='muted'>live, per second</p></div><span class='pill'><span class='dot'></span><span>LIVE</span></span></div>\n"
"          <chart id='mission_chart' type='line' data='42,55,48,61,58,72,66,80,74,90,84,96'></chart>\n"
"        </div>\n"
"        <div class='card panel'>\n"
"          <div class='panel-head'><h3>Subsystem health</h3><tag class='tag-ok'>nominal</tag></div>\n"
"          <div class='donut-wrap'><chart id='mission_donut' type='donut' data='38,24,18,12,8' colors='#6ea8fe,#8b5cf6,#34d399,#fbbf24,#22d3ee'></chart></div>\n"
"          <div class='legend'>\n"
"            <span class='legend-item'><span class='legend-dot' style='background:#6ea8fe'></span><span>Comms</span></span>\n"
"            <span class='legend-item'><span class='legend-dot' style='background:#8b5cf6'></span><span>Power</span></span>\n"
"            <span class='legend-item'><span class='legend-dot' style='background:#34d399'></span><span>Thermal</span></span>\n"
"            <span class='legend-item'><span class='legend-dot' style='background:#fbbf24'></span><span>Payload</span></span>\n"
"            <span class='legend-item'><span class='legend-dot' style='background:#22d3ee'></span><span>ADCS</span></span>\n"
"          </div>\n"
"        </div>\n"
"      </div>\n"
"      <div class='columns'>\n"
"        <div class='card panel'>\n"
"          <div class='panel-head'><h3>Bandwidth by region</h3><span class='muted'>Gbps</span></div>\n"
"          <chart id='mission_bar' type='bar' data='1.2,2.1,0.8,1.6,0.5'></chart>\n"
"        </div>\n"
"        <div class='card side-panel'>\n"
"          <div class='panel-head'><h3>Link and power</h3></div>\n"
"          <div class='metric'><span>Signal strength</span><span>92%</span></div>\n"
"          <div class='gauge-wrap'><gauge id='mission_g1' value='92'></gauge></div>\n"
"          <div class='metric'><span>Battery</span><span>78%</span></div>\n"
"          <div class='gauge-wrap'><gauge id='mission_g2' value='78'></gauge></div>\n"
"          <div class='metric'><span>Solar array</span><span>64%</span></div>\n"
"          <meter class='mini' value='64' max='100'></meter>\n"
"          <div class='metric'><span>Temp</span><span>-12 C</span></div>\n"
"          <meter class='mini' value='35' max='100'></meter>\n"
"        </div>\n"
"        <div class='card side-panel'>\n"
"          <div class='panel-head'><h3>Event log</h3><tag>streaming</tag></div>\n"
"          <div id='mission_log' class='activity'>\n"
"            <div class='activity-row'><span class='activity-dot'></span><span class='activity-text'>AOS at Alaska ground station</span><span class='activity-time'>12s</span></div>\n"
"            <div class='activity-row'><span class='activity-dot'></span><span class='activity-text'>Payload X-band lock acquired</span><span class='activity-time'>34s</span></div>\n"
"            <div class='activity-row'><span class='activity-dot'></span><span class='activity-text'>Orbit trim burn completed</span><span class='activity-time'>58s</span></div>\n"
"            <div class='activity-row'><span class='activity-dot'></span><span class='activity-text'>Star tracker calibration ok</span><span class='activity-time'>90s</span></div>\n"
"          </div>\n"
"        </div>\n"
"      </div>\n"
"      <div class='columns'>\n"
"        <div class='card panel'>\n"
"          <div class='panel-head'><h3>Fleet status</h3><span class='muted'>14 satellites</span></div>\n"
"          <div class='table'>\n"
"            <div class='trow thead'><span class='tc c-dev'>Satellite</span><span class='tc c-region'>Orbit</span><span class='tc c-load'>Link</span><span class='tc c-status'>Status</span></div>\n"
"            <div class='trow'><span class='tc c-dev mono'>SAT-01 Aurora</span><span class='tc c-region'>LEO 550km</span><span class='tc c-load'>92%</span><span class='tc c-status'><tag class='tag-ok'>nominal</tag></span></div>\n"
"            <div class='trow'><span class='tc c-dev mono'>SAT-02 Borealis</span><span class='tc c-region'>LEO 550km</span><span class='tc c-load'>78%</span><span class='tc c-status'><tag class='tag-ok'>nominal</tag></span></div>\n"
"            <div class='trow'><span class='tc c-dev mono'>SAT-03 Cascade</span><span class='tc c-region'>MEO 20k</span><span class='tc c-load'>41%</span><span class='tc c-status'><tag class='tag-warn'>degraded</tag></span></div>\n"
"            <div class='trow'><span class='tc c-dev mono'>SAT-04 Drift</span><span class='tc c-region'>GEO 36k</span><span class='tc c-load'>88%</span><span class='tc c-status'><tag class='tag-ok'>nominal</tag></span></div>\n"
"            <div class='trow'><span class='tc c-dev mono'>SAT-05 Eclipse</span><span class='tc c-region'>LEO 550km</span><span class='tc c-load'>0%</span><span class='tc c-status'><tag class='tag-off'>offline</tag></span></div>\n"
"          </div>\n"
"        </div>\n"
"        <div class='card side-panel'>\n"
"          <div class='panel-head'><h3>Active alerts</h3><badge class='badge-warn'>2</badge></div>\n"
"          <div class='alert'><icon name='warning' color='#ef4444'></icon><div><div class='alert-title'>SAT-05 signal lost</div><div class='muted'>12 min ago - LOS over Pacific</div></div></div>\n"
"          <div class='alert'><icon name='thermometer' color='#f59e0b'></icon><div><div class='alert-title'>SAT-03 payload warm</div><div class='muted'>3 min ago - 41C, trending up</div></div></div>\n"
"          <div class='actions'><button class='primary' onclick='refresh'>Diagnose</button><button class='ghost' onclick='alerts'>View all</button></div>\n"
"        </div>\n"
"      </div>\n"
"    </section>\n"
"    <section id='p8' class='page'>\n"
"      <div class='columns'>\n"
"        <div class='card panel grow-13'>\n"
"          <div class='panel-head'><h3>Glassmorphism</h3><tag>backdrop blur</tag></div>\n"
"          <div class='g-hero'>\n"
"            <div class='blob b1'></div>\n"
"            <div class='blob b2'></div>\n"
"            <div class='blob b3'></div>\n"
"            <glass class='g-card' blur='16' tint='0.12'></glass>\n"
"            <div class='g-inner'>\n"
"              <icon name='rocket' color='#ffffff'></icon>\n"
"              <div class='g-title'>Frosted panel</div>\n"
"              <div class='g-sub'>Backdrop blur - translucent tint - hairline edge</div>\n"
"            </div>\n"
"          </div>\n"
"        </div>\n"
"        <div class='card panel'>\n"
"          <div class='panel-head'><h3>Task tree</h3><tag>interactive</tag></div>\n"
"          <tree id='task_tree' row='28' fs='12'>\n"
"            <treenode state='done' icon='rocket' onclick='tree_toggle' class='strong'>Launch sequence\n"
"              <treenode state='done'>Telemetry check</treenode>\n"
"              <treenode state='done'>Orbit insertion</treenode>\n"
"            </treenode>\n"
"            <treenode state='active' icon='satellite' onclick='tree_toggle' class='strong'>Satellite ops\n"
"              <treenode state='active'>Downlink window</treenode>\n"
"              <treenode state='todo'>Payload calibrate</treenode>\n"
"            </treenode>\n"
"            <treenode state='todo' icon='shield' onclick='tree_toggle' class='strong'>Post-flight review\n"
"              <treenode state='todo'>Log audit</treenode>\n"
"              <treenode state='todo'>Archive telemetry</treenode>\n"
"            </treenode>\n"
"          </tree>\n"
"        </div>\n"
"      </div>\n"
"      <div class='columns'>\n"
"        <div class='card panel'>\n"
"          <div class='panel-head'><h3>Image display</h3><tag>bilinear</tag></div>\n"
"          <div class='img-row'>\n"
"            <img id='demo_logo' class='demo-logo'></img>\n"
"            <div class='img-txt'><div class='strong'>lm_set_image()</div><div class='muted'>Raw 0xRRGGBBAA buffer, scaled with bilinear filtering.</div></div>\n"
"          </div>\n"
"        </div>\n"
"        <div class='card panel ttf-card'>\n"
"          <div class='panel-head'><h3>TrueType font</h3><tag>runtime .ttf</tag></div>\n"
"          <ttf class='ttf-sample' font='ui' size='30'>Aa Bb Cc 0123</ttf>\n"
"        </div>\n"
"      </div>\n"
"    </section>\n"
"    <footer class='footer'><span class='muted'>Landmanles single-file demo - 100% software rendering - no libc in the core</span></footer>\n"
"  </main>\n"
"</div>\n"
"<dialog id='restart' class='modal'>\n"
"  <div class='modal-head'><div class='modal-icon'><icon name='warning' color='#ef4444'></icon></div><div><h3>Restart edge-node-01?</h3><p class='muted'>Running sessions will be interrupted.</p></div></div>\n"
"  <div class='modal-body'>\n"
"    <div class='kv'><span>Region</span><span>Shanghai</span></div>\n"
"    <div class='kv'><span>Uptime</span><span>42 days</span></div>\n"
"    <div class='kv'><span>Active jobs</span><span>3</span></div>\n"
"  </div>\n"
"  <div class='actions end'><button id='btn_cancel_modal' class='ghost' onclick='cancel_restart'>Cancel</button><button id='btn_confirm_modal' class='danger' onclick='confirm_restart'>Restart now</button></div>\n"
"</dialog>\n"
"</body></html>";

/* ============================================================================
 * 16.2 Document: stylesheet
 * ==========================================================================*/
static const char* demo_css =
":root {\n"
"  --bg: #f1f5f9;\n"
"  --surface: #ffffff;\n"
"  --surface-2: #f8fafc;\n"
"  --text: #0f172a;\n"
"  --muted: #64748b;\n"
"  --border: #e2e8f0;\n"
"  --accent: #6366f1;\n"
"  --shadow: #0f172a14;\n"
"}\n"
"html, body { height: 100%; }\n"
"body { background-color: var(--bg); color: var(--text); font-size: 13px; overflow: hidden; }\n"
"h1 { font-size: 26px; margin: 0; line-height: 1.2; }\n"
"h2 { font-size: 20px; margin: 0 0 8px 0; }\n"
"h3 { font-size: 14px; margin: 0 0 2px 0; }\n"
"p { margin: 0; }\n"
"a { color: var(--accent); text-decoration: underline; }\n"
"hr { margin: 12px 0; background-color: var(--border); }\n"
".app { display: flex; height: 100%; }\n"
".muted { color: var(--muted); font-size: 11px; }\n"
".mono { color: #334155; }\n"
"\n"
"/* ---- Sidebar ---- */\n"
".sidebar { width: 236px; flex: 0 0 236px; display: flex; flex-direction: column; padding: 18px 14px 16px 14px; background: linear-gradient(165deg, #0b1220, #1e1b4b 55%, #312e81); }\n"
".logo { display: flex; align-items: center; gap: 10px; margin-bottom: 20px; padding: 0 4px; }\n"
".logo-badge { width: 36px; height: 36px; flex-shrink: 0; border-radius: 10px; background: linear-gradient(135deg, #6366f1, #a855f7); display: flex; align-items: center; justify-content: center; }\n"
".logo-badge icon { width: 20px; height: 20px; }\n"
".logo-text { display: flex; flex-direction: column; }\n"
".logo-title { color: #ffffff; font-size: 13px; font-weight: bold; }\n"
".logo-sub { color: #94a3b8; font-size: 9px; }\n"
".nav { display: flex; flex-direction: column; gap: 4px; flex: 1 1 auto; }\n"
".navitem { display: flex; align-items: center; gap: 10px; padding: 9px 12px; border-radius: 9px; color: #c7d2fe; font-size: 12px; transition: background-color 0.18s ease, color 0.18s ease; }\n"
".navitem icon { width: 16px; height: 16px; flex-shrink: 0; }\n"
".navitem span { flex: 1 1 auto; }\n"
".navitem:hover { background-color: #ffffff1f; color: #ffffff; }\n"
".navitem.active { background-color: #6366f1; color: #ffffff; }\n"
".nav-badge { flex-shrink: 0; background-color: #ef4444; color: #ffffff; }\n"
".side-foot { display: flex; align-items: center; gap: 10px; padding-top: 14px; border-width: 1px 0 0 0; border-color: #ffffff1f; }\n"
".side-foot avatar { width: 34px; height: 34px; flex-shrink: 0; background-color: #4f46e5; }\n"
".who { display: flex; flex-direction: column; }\n"
".who-name { color: #e0e7ff; font-size: 12px; }\n"
".who-role { color: #94a3b8; font-size: 10px; }\n"
"\n"
"/* ---- Main area ---- */\n"
".main { flex: 1 1 0; overflow: auto; padding: 18px 22px; }\n"
".topbar { display: flex; justify-content: space-between; align-items: center; margin-bottom: 14px; }\n"
".crumb { display: flex; align-items: center; gap: 8px; font-size: 12px; }\n"
".slash { color: #cbd5e1; }\n"
".tools { display: flex; align-items: center; gap: 8px; }\n"
".search { width: 210px; height: 34px; font-size: 12px; padding: 0 12px; border-radius: 8px; background-color: var(--surface); border-width: 1px; border-color: var(--border); }\n"
".small-btn { font-size: 12px; padding: 7px 14px; }\n"
".icon-btn { width: 34px; height: 34px; padding: 9px; border-radius: 8px; background-color: var(--surface); border-width: 1px; border-color: var(--border); }\n"
".icon-btn icon { width: 16px; height: 16px; }\n"
".hero { display: flex; justify-content: space-between; align-items: flex-end; margin-bottom: 16px; }\n"
".hero-copy { flex: 1 1 auto; }\n"
".panel-title { flex: 1 1 auto; }\n"
".pill { flex: 0 0 auto; display: flex; align-items: center; gap: 8px; padding: 6px 12px; border-radius: 999px; background-color: #ecfdf5; color: #047857; font-size: 11px; }\n"
".dot { width: 8px; height: 8px; border-radius: 999px; background-color: #10b981; }\n"
"\n"
"/* ---- Cards & layout ---- */\n"
".columns { display: flex; gap: 14px; margin-bottom: 14px; align-items: flex-start; }\n"
".card { background-color: var(--surface); border-radius: 14px; border-width: 1px; border-color: var(--border); padding: 16px; box-shadow: 0 8px 22px var(--shadow); }\n"
".panel { flex: 1 1 0; }\n"
".side-panel { flex: 0 0 296px; }\n"
".panel-head { display: flex; justify-content: space-between; align-items: flex-start; margin-bottom: 10px; }\n"
".stats { display: flex; gap: 14px; margin-bottom: 14px; }\n"
".stat { flex: 1 1 0; background-color: var(--surface); border-radius: 14px; border-width: 1px; border-color: var(--border); padding: 14px 16px; box-shadow: 0 8px 22px var(--shadow); }\n"
".stat-top { display: flex; justify-content: space-between; align-items: center; }\n"
".stat-top icon { width: 16px; height: 16px; }\n"
".stat-label { color: var(--muted); font-size: 11px; }\n"
".stat-value { font-size: 28px; font-weight: bold; margin: 6px 0; }\n"
".stat-foot { display: flex; align-items: center; gap: 8px; margin-top: 6px; }\n"
".stat progress { width: 100%; height: 6px; }\n"
".up { background-color: #ecfdf5; color: #059669; }\n"
".badge-warn { background-color: #fef2f2; color: #dc2626; }\n"
"\n"
"/* ---- Charts & metrics ---- */\n"
".tabs { display: flex; gap: 4px; padding: 3px; border-radius: 9px; background-color: var(--surface-2); }\n"
".tab { padding: 5px 10px; font-size: 11px; border-radius: 7px; background-color: transparent; border-width: 0; color: var(--muted); box-shadow: none; transition: background-color 0.16s ease, color 0.16s ease; }\n"
".tab.active { background-color: var(--surface); color: var(--text); box-shadow: 0 1px 3px #0f172a1f; }\n"
"chart { height: 220px; }\n"
".chart-card chart { height: 140px; }\n"
".chart-card { padding: 14px; }\n"
".grow-13 { flex: 1.3; }\n"
".g-hero { position: relative; height: 210px; border-radius: 14px; overflow: hidden; background: linear-gradient(135deg, #1e293b, #312e81 55%, #0ea5e9); }\n"
".blob { position: absolute; border-radius: 999px; }\n"
".b1 { width: 150px; height: 150px; left: 26px; top: 18px; background: #f472b6; }\n"
".b2 { width: 120px; height: 120px; left: 150px; top: 96px; background: #34d399; }\n"
".b3 { width: 96px; height: 96px; left: 244px; top: 26px; background: #fbbf24; }\n"
".g-card { position: absolute; left: 24px; top: 38px; width: 258px; height: 140px; border-radius: 16px; z-index: 5; }\n"
".g-inner { position: absolute; left: 46px; top: 56px; width: 218px; z-index: 6; }\n"
".g-title { font-size: 18px; font-weight: 700; color: #ffffff; margin-top: 4px; }\n"
".g-sub { font-size: 11px; color: #eef2ff; margin-top: 2px; }\n"
".img-row { display: flex; align-items: center; gap: 14px; }\n"
".demo-logo { width: 96px; height: 96px; border-radius: 12px; }\n"
".img-txt { flex: 1 1 auto; font-size: 12px; }\n"
".ttf-card { height: 150px; }\n"
".ttf-sample { display: block; color: var(--text); }\n"
".legend { display: flex; align-items: center; gap: 14px; margin-top: 8px; }\n"
".legend-item { display: flex; align-items: center; gap: 6px; font-size: 11px; color: var(--muted); }\n"
".legend-dot { width: 8px; height: 8px; border-radius: 999px; background-color: var(--accent); }\n"
".legend-dot.alt { background-color: #f59e0b; }\n"
".legend-spacer { flex: 1 1 auto; }\n"
".gauge-wrap { display: flex; justify-content: center; margin: 4px 0 10px 0; }\n"
"gauge { width: 168px; height: 112px; }\n"
".donut-wrap { display: flex; justify-content: center; }\n"
".donut-wrap chart { width: 200px; height: 200px; }\n"
".metric { display: flex; justify-content: space-between; font-size: 11px; color: var(--muted); margin: 8px 0 4px 0; }\n"
".mini { width: 100%; height: 6px; margin-bottom: 2px; }\n"
".kv { display: flex; justify-content: space-between; font-size: 11px; padding: 4px 0; color: var(--muted); }\n"
".kv span:last-child { color: var(--text); }\n"
"\n"
"/* ---- Tables ---- */\n"
".table { display: block; }\n"
".trow { display: flex; align-items: center; padding: 9px 0; border-width: 0 0 1px 0; border-color: var(--border); }\n"
".trow.thead { border-width: 0; padding-top: 0; }\n"
".thead .tc { color: var(--muted); font-size: 10px; text-transform: uppercase; }\n"
".tc { flex: 1 1 0; font-size: 12px; }\n"
".c-dev { flex: 0 0 196px; }\n"
".c-region { flex: 0 0 136px; }\n"
".c-load { flex: 0 0 90px; }\n"
".c-status { flex: 0 0 104px; }\n"
".tag-ok { background-color: #ecfdf5; color: #047857; }\n"
".tag-warn { background-color: #fffbeb; color: #b45309; }\n"
".tag-off { background-color: #f1f5f9; color: #64748b; }\n"
"\n"
"/* ---- Forms ---- */\n"
".field { display: flex; align-items: center; gap: 10px; margin-bottom: 9px; }\n"
".field.top { align-items: flex-start; }\n"
".field-label { flex: 0 0 92px; font-size: 11px; color: var(--muted); }\n"
".ctl, .txt { flex-grow: 1; flex-shrink: 1; flex-basis: 0; height: 32px; font-size: 12px; padding: 0 10px; border-radius: 8px; background-color: var(--surface); border-width: 1px; border-color: var(--border); }\n"
"select.ctl { background-color: var(--surface); }\n"
".range { flex-grow: 1; flex-shrink: 1; flex-basis: 0; }\n"
"textarea { width: 100%; height: 76px; font-size: 12px; border-radius: 8px; background-color: var(--surface); border-width: 1px; border-color: var(--border); }\n"
".value-pill { padding: 3px 8px; border-radius: 6px; font-size: 11px; background-color: var(--surface-2); color: var(--text); }\n"
".actions { display: flex; gap: 8px; margin-top: 12px; }\n"
".actions.end { justify-content: flex-end; }\n"
".hint { margin-top: 10px; font-size: 11px; color: var(--muted); }\n"
".radio-row { display: flex; align-items: center; gap: 14px; flex-wrap: wrap; }\n"
".radio-row label { display: flex; align-items: center; gap: 4px; font-size: 12px; }\n"
".pref { display: flex; align-items: center; justify-content: space-between; gap: 10px; padding: 7px 0; font-size: 12px; }\n"
".pref-range { width: 120px; flex-basis: 120px; }\n"
".filters { display: flex; align-items: center; gap: 8px; }\n"
".filter-input { width: 170px; flex-basis: 170px; }\n"
".filter-select { width: 164px; flex-basis: 164px; }\n"
".scroll-table { max-height: 300px; overflow: auto; }\n"
".danger-card { display: flex; justify-content: space-between; align-items: center; }\n"
".danger-card .actions { margin-top: 0; }\n"
"\n"
"/* ---- Alerts ---- */\n"
".alert-card { display: flex; align-items: center; gap: 12px; margin-bottom: 10px; padding: 14px 16px; border-radius: 12px; background-color: var(--surface); border-width: 1px; border-color: var(--border); box-shadow: 0 6px 18px var(--shadow); }\n"
".alert-icon { width: 36px; height: 36px; flex-shrink: 0; border-radius: 10px; display: flex; align-items: center; justify-content: center; }\n"
".alert-icon icon { width: 18px; height: 18px; }\n"
".alert-icon.red { background-color: #fef2f2; }\n"
".alert-icon.amber { background-color: #fffbeb; }\n"
".alert-icon.blue { background-color: #eff6ff; }\n"
".alert-icon.green { background-color: #ecfdf5; }\n"
".alert-body { flex: 1 1 auto; }\n"
".alert-title { font-size: 13px; font-weight: bold; margin-bottom: 2px; }\n"
".alert-time { font-size: 11px; color: var(--muted); }\n"
".alert { display: flex; align-items: flex-start; gap: 10px; padding: 10px 12px; margin-bottom: 8px; border-radius: 10px; background-color: var(--surface-2); }\n"
".alert icon { width: 18px; height: 18px; flex-shrink: 0; margin-top: 1px; }\n"
".endpoint-row { display: flex; align-items: center; gap: 12px; padding: 7px 0; }\n"
".endpoint-row .c-dev { flex: 0 0 210px; }\n"
".grow { flex: 1 1 auto; }\n"
".endpoint-pct { flex: 0 0 48px; text-align: right; font-size: 11px; color: var(--muted); }\n"
"\n"
"/* ---- Component gallery ---- */\n"
".gallery-row { display: flex; align-items: center; gap: 10px; flex-wrap: wrap; margin-bottom: 14px; }\n"
".gallery-row icon { width: 20px; height: 20px; margin-right: 2px; }\n"
".footer { padding: 10px 0 20px 0; text-align: center; }\n"
".activity-row { display: flex; align-items: center; gap: 8px; padding: 5px 0; font-size: 11px; color: var(--muted); }\n"
".activity-dot { width: 6px; height: 6px; flex-shrink: 0; border-radius: 999px; background-color: var(--accent); }\n"
".activity-text { flex: 1 1 auto; color: var(--text); }\n"
".activity-time { flex-shrink: 0; color: var(--muted); }\n"
"\n"
"/* ---- Containers & overlays ---- */\n"
".page { display: none; }\n"
".page.active { display: block; }\n"
".modal { width: 440px; }\n"
".modal-head { display: flex; align-items: center; gap: 12px; margin-bottom: 12px; }\n"
".modal-icon { width: 38px; height: 38px; flex-shrink: 0; border-radius: 10px; background-color: #fef2f2; display: flex; align-items: center; justify-content: center; }\n"
".modal-icon icon { width: 20px; height: 20px; }\n"
".modal-body { padding: 10px 0 4px 0; border-width: 1px 0 0 0; border-color: var(--border); }\n"
".modal .actions { margin-top: 14px; }\n";

/* ============================================================================
 * 16.3 Demo runtime state
 * ==========================================================================*/
static lm_ctx*  demo_ctx;
static uint32_t demo_pixels[DEMO_W * DEMO_H];
static int      demo_dark;
static int      demo_page;

static const char* demo_nav_ids[8] = { "n1", "n2", "n3", "n4", "n5", "n6", "n7", "n8" };
static const char* demo_page_ids[8] = { "p1", "p2", "p3", "p4", "p5", "p6", "p7", "p8" };
static const char* demo_titles[8] = {
    "Device Overview",
    "Analytics",
    "Devices",
    "Alerts",
    "Settings",
    "Component Gallery",
    "Mission Control",
    "Graphics Lab"
};
static const char* demo_subs[8] = {
    "Realtime telemetry from 128 edge nodes",
    "Traffic, latency and error budget breakdown",
    "Fleet inventory and per-node status",
    "Active incidents and notification rules",
    "Workspace, identity and automation",
    "Every built-in widget in one place",
    "Live satellite operations console",
    "Glass, images, task tree and TrueType text"
};
static const char* demo_crumbs[8] = {
    "Overview", "Analytics", "Devices", "Alerts", "Settings", "Gallery", "Mission", "Graphics"
};

/* Persistent strings: toast only stores pointers, which must not point to temporary stack buffers. */
static char demo_msg_a[256];
static char demo_msg_b[256];

/* ============================================================================
 * 16.4 Interaction callbacks
 *
 * All callbacks are registered via lm_on(); HTML references them by name with onclick/onchange/oninput.
 * Callbacks only call the public API, so this code works on bare metal too.
 * ==========================================================================*/

static int demo_streq_(const char* a, const char* b) {
    if (!a || !b) return a == b;
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

static int demo_contains_(const char* hay, const char* needle) {
    if (!hay || !needle) return 0;
    for (const char* p = hay; *p; p++) {
        const char* q = p;
        const char* r = needle;
        while (*q && *r && *q == *r) { q++; r++; }
        if (!*r) return 1;
    }
    return 0;
}

/* Append a line to the activity log, demonstrating lm_append_html() for dynamic DOM mutation. */
static void demo_log(lm_ctx* c, const char* text) {
    lm_node* log = lm_by_id(c, "activity");
    if (!log || !text) return;
    char html[320];
    int t = (int)lm_time(c);
    int n = 0;
    /* hand-built concatenation, avoids relying on snprintf return-value differences */
    const char* head = "<div class='activity-row'><span class='activity-dot'></span>"
                       "<span class='activity-text'>";
    while (head[n]) { html[n] = head[n]; n++; }
    for (const char* p = text; *p && n < 200; p++) html[n++] = *p;
    const char* mid = "</span><span class='activity-time'>";
    for (const char* p = mid; *p; p++) html[n++] = *p;
    char num[16];
    int k = 0;
    if (t <= 0) num[k++] = '0';
    else {
        char rev[12];
        int r = 0;
        int v = t;
        while (v > 0 && r < 11) { rev[r++] = (char)('0' + v % 10); v /= 10; }
        while (r > 0) num[k++] = rev[--r];
    }
    for (int i = 0; i < k; i++) html[n++] = num[i];
    const char* tail = "s</span></div>";
    for (const char* p = tail; *p; p++) html[n++] = *p;
    html[n] = 0;
    lm_append_html(c, log, html);
}

static void demo_nav(lm_ctx* c, lm_node* n, void* u) {
    (void)u;
    int idx = n ? lm_attr_int(n, "data-page", 0) : 0;
    if (idx < 0) idx = 0;
    if (idx > 7) idx = 7;
    demo_page = idx;
    for (int i = 0; i < 8; i++) {
        lm_node* nav = lm_by_id(c, demo_nav_ids[i]);
        lm_node* page = lm_by_id(c, demo_page_ids[i]);
        if (nav) lm_toggle_class(c, nav, "active", i == idx);
        if (page) lm_toggle_class(c, page, "active", i == idx);
    }
    lm_node* crumb = lm_by_id(c, "crumb_current");
    if (crumb) lm_set_text(c, crumb, demo_crumbs[idx]);
    lm_node* title = lm_by_id(c, "page_title");
    if (title) lm_set_text(c, title, demo_titles[idx]);
    lm_node* sub = lm_by_id(c, "page_sub");
    if (sub) lm_set_text(c, sub, demo_subs[idx]);
}

static void demo_tab(lm_ctx* c, lm_node* n, void* u) {
    (void)u;
    int idx = n ? lm_attr_int(n, "data-tab", 0) : 0;
    lm_node* live = lm_by_id(c, "tab_live");
    lm_node* week = lm_by_id(c, "tab_week");
    lm_toggle_class(c, live, "active", idx == 0);
    lm_toggle_class(c, week, "active", idx == 1);
    lm_node* chart = lm_by_id(c, "chart");
    if (chart) {
        if (idx == 0) {
            lm_set_attr(c, chart, "data", "18,26,22,34,30,44,38,52,46,60,54,68");
            lm_set_attr(c, chart, "type", "area");
        } else {
            lm_set_attr(c, chart, "data", "42,58,64,51,72,88,76,94,68,82,90,74");
            lm_set_attr(c, chart, "type", "line");
        }
    }
    lm_node* title = lm_by_id(c, "chart_title");
    if (title) lm_set_text(c, title, idx == 0 ? "Realtime load" : "Weekly load");
}

static void demo_theme(lm_ctx* c, lm_node* n, void* u) {
    (void)n;
    (void)u;
    demo_dark = !demo_dark;
    lm_set_theme_dark(c, demo_dark);
    lm_node* icon = lm_by_id(c, "theme_icon");
    if (icon) lm_set_attr(c, icon, "name", demo_dark ? "sun" : "moon");
    lm_toast(c, demo_dark ? "Dark theme enabled" : "Light theme enabled");
    demo_log(c, demo_dark ? "Switched to dark theme" : "Switched to light theme");
}

/* Collapse / expand a task-tree node (marks it 'collapsed'). */
static void demo_tree_toggle(lm_ctx* c, lm_node* n, void* u) {
    (void)u;
    if (!n) return;
    int collapsed = lm_has_class(n, "collapsed");
    lm_toggle_class(c, n, "collapsed", !collapsed);
}

static void demo_refresh(lm_ctx* c, lm_node* n, void* u) {
    (void)n;
    (void)u;
    lm_toast(c, "Telemetry refreshed");demo_log(c, "Telemetry refreshed");
}

static void demo_alerts(lm_ctx* c, lm_node* n, void* u) {
    (void)n;
    (void)u;
    lm_toast(c, "3 alerts: 2 critical, 1 warning");
}

static void demo_wipe(lm_ctx* c, lm_node* n, void* u) {
    (void)n;
    (void)u;
    lm_toast(c, "Cache wipe queued for 128 nodes");
}

static void demo_mode_changed(lm_ctx* c, lm_node* n, void* u) {
    (void)n;
    (void)u;
    const char* v = lm_value(lm_by_id(c, "mode"));
    snprintf(demo_msg_a, sizeof(demo_msg_a), "Mode switched to %s", v ? v : "?");
    lm_set_text(c, lm_by_id(c, "status_text"), demo_msg_a);
    lm_toast(c, demo_msg_a);
}

static void demo_bright_changed(lm_ctx* c, lm_node* n, void* u) {
    (void)u;
    float v = lm_node_value(n);
    snprintf(demo_msg_a, sizeof(demo_msg_a), "%d%%", (int)(v + 0.5f));
    lm_set_text(c, lm_by_id(c, "bright_label"), demo_msg_a);
}

static void demo_notify_changed(lm_ctx* c, lm_node* n, void* u) {
    (void)u;
    int on = lm_is_checked(n);
    snprintf(demo_msg_b, sizeof(demo_msg_b), "Notifications %s",
             on ? "enabled" : "disabled");
    lm_toast(c, demo_msg_b);
}

static void demo_auto_changed(lm_ctx* c, lm_node* n, void* u) {
    (void)u;
    int on = lm_is_checked(n);
    snprintf(demo_msg_b, sizeof(demo_msg_b), "Auto update %s",
             on ? "enabled" : "disabled");
    lm_toast(c, demo_msg_b);
}

static void demo_apply(lm_ctx* c, lm_node* n, void* u) {
    (void)n;
    (void)u;
    lm_node* mode = lm_by_id(c, "mode");
    lm_node* bright = lm_by_id(c, "bright");
    lm_node* name = lm_by_id(c, "dev_name");
    snprintf(demo_msg_a, sizeof(demo_msg_a), "Applied: %s / %d%% / %s",
             lm_value(mode), (int)lm_node_value(bright), lm_value(name));
    lm_set_text(c, lm_by_id(c, "status_text"), demo_msg_a);
    lm_toast(c, demo_msg_a);
    demo_log(c, demo_msg_a);
}

static void demo_reset(lm_ctx* c, lm_node* n, void* u) {
    (void)n;
    (void)u;
    lm_node* mode = lm_by_id(c, "mode");
    lm_node* bright = lm_by_id(c, "bright");
    lm_node* notify = lm_by_id(c, "notify");
    lm_node* autosw = lm_by_id(c, "auto_switch");
    lm_node* name = lm_by_id(c, "dev_name");
    if (mode) lm_set_value(c, mode, "Automatic");
    if (bright) lm_set_node_value(c, bright, 66.0f);
    if (notify) lm_set_checked(c, notify, 1);
    if (autosw) lm_set_checked(c, autosw, 1);
    if (name) lm_set_value(c, name, "Rack A");
    lm_set_text(c, lm_by_id(c, "bright_label"), "66%");
    lm_set_text(c, lm_by_id(c, "status_text"), "Defaults restored.");
    lm_toast(c, "Defaults restored");
    demo_log(c, "Defaults restored");
}

static void demo_open_restart(lm_ctx* c, lm_node* n, void* u) {
    (void)n;
    (void)u;
    lm_modal(c, lm_by_id(c, "restart"), 1);
}

static void demo_cancel_restart(lm_ctx* c, lm_node* n, void* u) {
    (void)n;
    (void)u;
    lm_modal(c, lm_by_id(c, "restart"), 0);
}

static void demo_confirm_restart(lm_ctx* c, lm_node* n, void* u) {
    (void)n;
    (void)u;
    lm_toast(c, "Restarting edge-node-01...");
    demo_log(c, "Restart requested for edge-node-01");
    lm_modal(c, lm_by_id(c, "restart"), 0);
}

/* Simulate a live telemetry tick on the Mission Control page: shift the chart,
 * donut and bar data, nudge the gauges and throughput figure, and append a
 * fresh event-log row. Uses only the public DOM API, so it works bare-metal. */
static void demo_mission_tick(lm_ctx* c, int variant) {
    lm_node* chart = lm_by_id(c, "mission_chart");
    lm_node* donut = lm_by_id(c, "mission_donut");
    lm_node* bar   = lm_by_id(c, "mission_bar");
    lm_node* g1    = lm_by_id(c, "mission_g1");
    lm_node* g2    = lm_by_id(c, "mission_g2");
    lm_node* tp    = lm_by_id(c, "mission_tp");
    lm_node* log   = lm_by_id(c, "mission_log");
    if (variant == 1) {
        if (chart) lm_set_attr(c, chart, "data", "52,61,58,70,66,80,74,88,82,96,90,104");
        if (donut) lm_set_attr(c, donut, "data", "42,22,16,12,8");
        if (bar)   lm_set_attr(c, bar, "data", "1.4,2.3,0.9,1.8,0.6");
        if (g1) { lm_set_node_value(c, g1, 96.0f); lm_set_attr(c, g1, "value", "96"); }
        if (g2) { lm_set_node_value(c, g2, 74.0f); lm_set_attr(c, g2, "value", "74"); }
        if (tp) lm_set_text(c, tp, "1.92 Gbps");
        if (log) lm_append_html(c, log,
            "<div class='activity-row'><span class='activity-dot'></span>"
            "<span class='activity-text'>Handover to Hawaii ground station</span>"
            "<span class='activity-time'>3s</span></div>");
    } else {
        if (chart) lm_set_attr(c, chart, "data", "60,68,64,78,74,88,82,96,90,104,98,112");
        if (donut) lm_set_attr(c, donut, "data", "46,20,14,12,8");
        if (bar)   lm_set_attr(c, bar, "data", "1.6,2.5,1.0,2.0,0.7");
        if (g1) { lm_set_node_value(c, g1, 88.0f); lm_set_attr(c, g1, "value", "88"); }
        if (g2) { lm_set_node_value(c, g2, 81.0f); lm_set_attr(c, g2, "value", "81"); }
        if (tp) lm_set_text(c, tp, "2.05 Gbps");
        if (log) lm_append_html(c, log,
            "<div class='activity-row'><span class='activity-dot'></span>"
            "<span class='activity-text'>Payload X-band downlink nominal</span>"
            "<span class='activity-time'>1s</span></div>");
    }
}

/* ============================================================================
 * 16.5 Frame driver & screenshot utilities
 * ==========================================================================*/

static void demo_render(lm_ctx* ui, lm_input* in) {
    lm_frame(ui, in, 1.0f / 60.0f, demo_pixels, DEMO_W, DEMO_H, DEMO_W);
}

static void demo_idle(lm_ctx* ui, int frames) {
    for (int i = 0; i < frames; i++) {
        lm_input in;
        lm_input_begin(&in, DEMO_W, DEMO_H);
        lm_input_mouse(&in, -40.0f, -40.0f);
        demo_render(ui, &in);
    }
}

static void demo_hover(lm_ctx* ui, lm_node* n) {
    if (!n) return;
    lm_rect r = lm_rect_of(n);
    lm_input in;
    lm_input_begin(&in, DEMO_W, DEMO_H);
    lm_input_mouse(&in, r.x + r.w * 0.5f, r.y + r.h * 0.5f);
    demo_render(ui, &in);
}

static void demo_click_xy(lm_ctx* ui, float x, float y) {
    lm_input in;
    lm_input_begin(&in, DEMO_W, DEMO_H);
    lm_input_mouse(&in, x, y);
    lm_input_button(&in, 0, 1);
    demo_render(ui, &in);

    lm_input_begin(&in, DEMO_W, DEMO_H);
    lm_input_mouse(&in, x, y);
    lm_input_button(&in, 0, 0);
    demo_render(ui, &in);
}

static void demo_click(lm_ctx* ui, lm_node* n) {
    if (!n) return;
    lm_rect r = lm_rect_of(n);
    demo_click_xy(ui, r.x + r.w * 0.5f, r.y + r.h * 0.5f);
}

static void demo_wheel_at(lm_ctx* ui, float x, float y, float delta) {
    lm_input in;
    lm_input_begin(&in, DEMO_W, DEMO_H);
    lm_input_mouse(&in, x, y);
    lm_input_wheel(&in, delta);
    demo_render(ui, &in);
}

static void demo_type(lm_ctx* ui, const char* text) {
    lm_input in;
    lm_input_begin(&in, DEMO_W, DEMO_H);
    lm_input_mouse(&in, -40.0f, -40.0f);
    for (const char* p = text; *p; p++) {
        lm_input_char(&in, (uint32_t)(unsigned char)*p, 0);
    }
    demo_render(ui, &in);
}

static void demo_shot(const char* path) {
    int ok = lm_host_write_png(path, demo_pixels, DEMO_W, DEMO_H);
    printf("  [shot] %-24s %s\n", path, ok ? "ok" : "FAILED");
}

/* ============================================================================
 * 16.6 Self-check: verify layout and state via the public API
 * ==========================================================================*/

static int demo_failures;

static void demo_check(int cond, const char* what) {
    printf("  [%s] %s\n", cond ? " ok " : "FAIL", what);
    if (!cond) demo_failures++;
}

/* handler used by the lm_lvgl_run() self-check below */
static int  demo_cmd_calls;
static char demo_cmd_last[64];
static void demo_cmd_cb(const char* args, void* user) {
    (void)user;
    demo_cmd_calls++;
    int i = 0;
    if (args) while (args[i] && i < 63) { demo_cmd_last[i] = args[i]; i++; }
    demo_cmd_last[i] = 0;
}

/* ---- task-manager demo: an overlay window driven by lm_lvgl_run() ------- */
static lm_task_screen* demo_tm_screen;
static lm_ctx*         demo_tm_ctx;
static int             demo_tm_mgr = -1;

static void demo_tm_refresh(void) {
    if (!demo_tm_screen || !demo_tm_ctx) return;
    lm_task_info info[8];
    int n = lm_task_get(demo_tm_screen, info, 8);
    char buf[48];
    lm_node* cnt = lm_by_id(demo_tm_ctx, "tm_count");
    if (cnt) {
        snprintf(buf, sizeof buf, "%d namespaces", n);
        lm_set_text(demo_tm_ctx, cnt, buf);
    }
    for (int i = 0; i < 4; i++) {
        const lm_task_info* e = NULL;
        for (int k = 0; k < n; k++) if (info[k].index == i) { e = &info[k]; break; }
        char id[16];
        snprintf(id, sizeof id, "tm_time%d", i);
        lm_node* tn = lm_by_id(demo_tm_ctx, id);
        snprintf(id, sizeof id, "tm_state%d", i);
        lm_node* sn = lm_by_id(demo_tm_ctx, id);
        if (e) {
            snprintf(buf, sizeof buf, "%.1fs", e->uptime);
            if (tn) lm_set_text(demo_tm_ctx, tn, buf);
            if (sn) lm_set_text(demo_tm_ctx, sn, e->running ? "RUN" : "CLOSED");
        } else {
            if (tn) lm_set_text(demo_tm_ctx, tn, "-");
            if (sn) lm_set_text(demo_tm_ctx, sn, "CLOSED");
        }
    }
}
static void demo_tm_open_cb(const char* a, void* u) {
    (void)a; (void)u;
    if (demo_tm_screen && demo_tm_mgr >= 0) lm_task_set_visible(demo_tm_screen, demo_tm_mgr, 1);
}
static void demo_tm_hide_cb(const char* a, void* u) {
    (void)a; (void)u;
    if (demo_tm_screen && demo_tm_mgr >= 0) lm_task_set_visible(demo_tm_screen, demo_tm_mgr, 0);
}
static void demo_tm_refresh_cb(const char* a, void* u) { (void)a; (void)u; demo_tm_refresh(); }
static void demo_tm_kill_cb(const char* a, void* u) {
    (void)u;
    if (demo_tm_screen && a && a[0]) lm_task_kill_name(demo_tm_screen, a);
}

#if LM_LVGL_COMPAT
/* ---- LVGL compatibility demo callback ---------------------------------- */
static int demo_lv_clicks;
static void demo_lv_on_click(lv_event_t* e) {
    (void)e;
    demo_lv_clicks++;
    lm_ctx* ctx = lm_lvgl_ctx();
    lm_node* st = ctx ? lm_by_id(ctx, "lv_status") : NULL;
    if (st) {
        char b[48];
        snprintf(b, sizeof b, "button clicks: %d", demo_lv_clicks);
        lm_set_text(ctx, st, b);
    }
}
static int demo_lv_timer_ticks;
static void demo_lv_timer_cb(lv_timer_t* t) { (void)t; demo_lv_timer_ticks++; }
static int demo_lv_anim_val;
static void demo_lv_anim_exec(void* var, int32_t v) { if (var) *(int*)var = (int)v; }
#endif /* LM_LVGL_COMPAT */

static size_t demo_font_len;

static void demo_self_test(lm_ctx* ui) {
    printf("\nself-test:\n");
    for (int i = 0; i < 8; i++) {
        lm_node* nav = lm_by_id(ui, demo_nav_ids[i]);
        lm_node* page = lm_by_id(ui, demo_page_ids[i]);
        demo_check(nav != NULL, "nav item exists");
        demo_check(page != NULL, "page exists");
    }
    demo_check(lm_by_id(ui, "mission_donut") != NULL, "mission donut chart exists");
    demo_check(lm_by_id(ui, "mission_chart") != NULL, "mission telemetry chart exists");
    demo_check(lm_by_id(ui, "n7") != NULL, "mission nav item exists");
    demo_check(lm_by_id(ui, "gal_spark") != NULL, "sparkline chart exists");
    demo_check(lm_by_id(ui, "gal_heat") != NULL, "heatmap chart exists");
    demo_check(lm_by_id(ui, "gal_radar") != NULL, "radar chart exists");
    demo_check(lm_by_id(ui, "gal_hbar") != NULL, "hbar chart exists");
    demo_check(lm_icon_by_name("rocket") == BG_ICON_ROCKET, "new icon registered");
    demo_check(lm_by_id(ui, "demo_logo") != NULL, "image node exists");
    demo_check(lm_by_id(ui, "task_tree") != NULL, "task tree exists");
    demo_check(demo_font_len == 0 || lm_ttf_find(ui, "ui") != NULL, "ttf font registered");
    lm_node* p1 = lm_by_id(ui, "p1");
    lm_node* p2 = lm_by_id(ui, "p2");
    demo_check(lm_node_visible(p1) == 1, "overview page visible at end");
    demo_check(lm_node_visible(p2) == 0, "analytics page hidden at end");

    lm_node* stat = lm_by_id(ui, "stat_devices");
    lm_rect sr = lm_rect_of(stat);
    demo_check(sr.w > 100.0f && sr.h > 80.0f, "stat card has sane size");

    lm_node* chart = lm_by_id(ui, "chart");
    lm_rect cr = lm_rect_of(chart);
    demo_check(cr.h >= 150.0f, "chart height >= 150");

    lm_node* n1 = lm_by_id(ui, "n1");
    lm_rect nr = lm_rect_of(n1);
    demo_check(nr.x >= 0.0f && nr.x < 220.0f, "nav sits inside sidebar");
    demo_check(nr.w > 100.0f, "nav item is wide enough");

    lm_node* mode = lm_by_id(ui, "mode");
    demo_check(demo_streq_(lm_value(mode), "Manual"), "select value kept");

    lm_node* bright = lm_by_id(ui, "bright");
    demo_check(lm_node_value(bright) > 60.0f, "range value kept");

    lm_node* autosw = lm_by_id(ui, "auto_switch");
    demo_check(lm_is_checked(autosw) == 1, "switch stays checked");

    lm_node* notify = lm_by_id(ui, "pref_notify");
    demo_check(lm_is_checked(notify) == 0, "switch toggled off by click");

    lm_node* profile = lm_by_id(ui, "profile_name");
    demo_check(demo_contains_(lm_value(profile), "ops"), "text input received typing");

    lm_node* modal = lm_by_id(ui, "restart");
    lm_rect mr = lm_rect_of(modal);
    demo_check(mr.w == 0.0f, "modal closed after cancel");

    lm_node* icon = lm_by_id(ui, "theme_icon");
    demo_check(demo_streq_(lm_attr(icon, "name"), "sun"), "theme icon switched");

    lm_node* activity = lm_by_id(ui, "activity");
    lm_rect ar = lm_rect_of(activity);
    demo_check(ar.h > 20.0f, "activity log grew via DOM API");

    demo_check(lm_time(ui) > 0.0f, "time advanced");

    printf("self-test finished: %d failure(s)\n", demo_failures);
}

/* ============================================================================
 * 16.7 Demo main function
 * ==========================================================================*/

/* --- Graphics Lab demo helpers: procedural logo + runtime TTF load -------- */
static uint32_t demo_logo_px[64 * 64];
static unsigned char demo_font_buf[1024 * 1024];

static void demo_build_logo(void) {
    for (int y = 0; y < 64; y++) {
        for (int x = 0; x < 64; x++) {
            float nx = ((float)x + 0.5f) / 64.0f * 2.0f - 1.0f;
            float ny = ((float)y + 0.5f) / 64.0f * 2.0f - 1.0f;
            float d2 = nx * nx + ny * ny;
            float t = (nx + 1.0f) * 0.5f;
            int r = (int)(110.0f + (139.0f - 110.0f) * t);
            int g = (int)(168.0f + (92.0f - 168.0f) * t);
            int b = (int)(254.0f + (246.0f - 254.0f) * t);
            if (d2 > 0.92f) { r = 16; g = 18; b = 30; }
            else {
                if (d2 > 0.38f && d2 < 0.50f) { r = 255; g = 255; b = 255; }
                if (d2 < 0.09f) { r = 255; g = 255; b = 255; }
            }
            demo_logo_px[y * 64 + x] = ((uint32_t)r << 24) | ((uint32_t)g << 16) |
                                       ((uint32_t)b << 8) | 0xFFu;
        }
    }
}

/* 16x16 QOI test image: RUN, DIFF, LUMA, INDEX and RGB paths. */
static const unsigned char demo_qoi_logo[] = {
    0x71,0x6f,0x69,0x66,0x00,0x00,0x00,0x10,0x00,0x00,0x00,0x10,0x04,0x00,0xfe,0x0a,
    0x14,0x1e,0xc2,0x7f,0xa5,0x88,0x09,0xa7,0x88,0x09,0xc1,0xbe,0x88,0x7f,0xa5,0x88,
    0x09,0xc2,0x18,0x23,0x09,0x32,0x09,0xc1,0x0b,0x1a,0x25,0x09,0xc2,0x18,0x23,0x09,
    0x32,0x09,0xc1,0x0b,0x1a,0x25,0x09,0xc2,0x18,0x23,0x09,0x32,0x09,0xc1,0x0b,0x1a,
    0x25,0x09,0xc2,0x18,0x23,0x09,0x32,0x09,0xc1,0x0b,0x1a,0x25,0x09,0xc2,0x18,0x23,
    0x09,0x32,0x09,0xc1,0x0b,0x1a,0x25,0x09,0xc2,0x18,0x23,0x09,0x32,0x09,0xc1,0x0b,
    0x1a,0x25,0x09,0xc2,0x18,0x23,0x09,0x32,0x09,0xc1,0x0b,0x1a,0x25,0x09,0xc2,0x18,
    0x23,0x09,0x32,0x09,0xc1,0x0b,0x1a,0x25,0x09,0xc2,0x18,0x23,0x09,0x32,0x09,0xc1,
    0x0b,0x1a,0x25,0x09,0xc2,0x18,0x23,0x09,0x32,0x09,0xc1,0x0b,0x1a,0x25,0x09,0xc2,
    0x18,0x23,0x09,0x32,0x09,0xc1,0x0b,0x1a,0x25,0x09,0xc2,0x18,0x23,0x09,0x32,0x09,
    0xc1,0x0b,0x1a,0x25,0x09,0xc2,0x18,0x23,0x09,0x32,0x09,0xc1,0x0b,0x1a,0x25,0x09,
    0xc2,0x18,0x23,0x09,0x32,0x09,0xc1,0x0b,0x1a,0x25,0x09,0xc2,0x18,0x23,0x09,0x32,
    0x09,0xc1,0x0b,0x1a,0x25,0x09,0xc2,0x18,0x23,0x09,0x32,0x09,0xc1,0x0b,0x1a,0x25,
    0x09,0xc2,0x18,0x23,0x09,0x32,0x09,0xc1,0x0b,0x1a,0x25,0x09,0xc2,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x01,
};
#define DEMO_QOI_LAST 0x0A141EFFu
static int demo_load_font(const char* path) {
    FILE* f;
    long size;
    size_t n;
    if (!path || !path[0]) return 0;
    f = fopen(path, "rb");
    if (!f) return 0;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return 0; }
    size = ftell(f);
    if (size < 12 || (size_t)size > sizeof(demo_font_buf)) { fclose(f); return 0; }
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return 0; }
    n = fread(demo_font_buf, 1, (size_t)size, f);
    fclose(f);
    if (n != (size_t)size) return 0;
    demo_font_len = n;
    return lm_load_ttf(demo_ctx, "ui", demo_font_buf, n);
}

/* Explicitly requested fonts are reported when they cannot be used. */
static int demo_load_font_path(const char* path) {
    if (demo_load_font(path)) return 1;
    printf("TTF: cannot load '%s' (missing, or larger than %d KB); "
           "using the built-in bitmap font\n", path, (int)(sizeof(demo_font_buf) / 1024));
    return 0;
}

/* Font selection order: argv[1], then LM_DEMO_FONT (environment variable or
 * compile-time string), then a few conventional system fonts. */
static int demo_load_default_font(const char* path) {
    static const char* candidates[] = {
        "/workspace/easygui-website/_shared/fonts/InstrumentSans-Regular.ttf",
        "/workspace/easygui-website/_shared/fonts/BricolageGrotesque-Regular.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/ubuntu/Ubuntu-R.ttf",
        "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
        "C:/Windows/Fonts/segoeui.ttf"
    };
    if (path && path[0]) return demo_load_font_path(path);
#ifdef LM_DEMO_FONT
    if (LM_DEMO_FONT[0]) return demo_load_font_path(LM_DEMO_FONT);
#endif
    path = getenv("LM_DEMO_FONT");
    if (path && path[0]) return demo_load_font_path(path);
    for (int i = 0; i < BG_ARRAY_COUNT(candidates); i++)
        if (demo_load_font(candidates[i])) return 1;
    return 0;
}

/* Large wallpaper (480x300) for the window-manager demo: procedural gradient
 * with a teal glow and faint diagonal bands, scaled to cover the surface. */
static uint32_t demo_wall_px[480 * 300];
static void demo_build_wall(void) {
    for (int y = 0; y < 300; y++) {
        for (int x = 0; x < 480; x++) {
            float u = (float)x / 479.0f;
            float v = (float)y / 299.0f;
            float dx = u - 0.55f, dy = v - 0.42f;
            float d2 = dx * dx + dy * dy;
            float glow = 1.0f - d2 * 2.2f;
            if (glow < 0.0f) glow = 0.0f;
            float edge = (u < 0.08f || u > 0.92f || v < 0.08f || v > 0.92f) ? 0.8f : 1.0f;
            int band = (((x + y) / 14) & 1) ? 6 : 0;
            int r = (int)((26.0f + 34.0f * glow) * edge) + band;
            int g = (int)((36.0f + 96.0f * glow) * edge) + band;
            int b = (int)((62.0f + 92.0f * glow) * edge) + band;
            if (r > 255) r = 255;
            if (g > 255) g = 255;
            if (b > 255) b = 255;
            demo_wall_px[y * 480 + x] = ((uint32_t)r << 24) | ((uint32_t)g << 16) |
                                        ((uint32_t)b << 8) | 0xFFu;
        }
    }
}

/* Global CJK font: loaded once, usable from every context (incl. windows and
 * tasks). A .ttc collection is accepted - the first face is used. */
static unsigned char demo_cjk_buf[6 * 1024 * 1024];
static int demo_load_global_cjk(void) {
    FILE* f = fopen("/usr/share/fonts/truetype/wqy/wqy-microhei.ttc", "rb");
    if (!f) return 0;
    size_t n = fread(demo_cjk_buf, 1, sizeof(demo_cjk_buf), f);
    fclose(f);
    if (n < 12) return 0;
    return lm_load_ttf_global("cjk", demo_cjk_buf, n);
}

/* Simulated foreign toolkit framebuffer (as an LVGL display would give us):
 * RGB565, 320x240, drawn with plain shapes - no Landmanles involvement at all. */
static uint16_t demo_fg_buf[320 * 240];
static int demo_fg_pressed, demo_fg_released, demo_fg_down;
static float demo_fg_x, demo_fg_y;

static uint16_t demo_rgb565(int r, int g, int b) {
    return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

static void demo_build_foreign(void) {
    for (int y = 0; y < 240; y++) {
        for (int x = 0; x < 320; x++) {
            int r = 16 + y * 20 / 240;
            int g = 24 + y * 34 / 240;
            int b = 44 + y * 48 / 240;
            demo_fg_buf[y * 320 + x] = demo_rgb565(r, g, b);
        }
    }
    for (int y = 0; y < 34; y++)
        for (int x = 0; x < 320; x++)
            demo_fg_buf[y * 320 + x] = demo_rgb565(15, 118, 110);
    /* header accent */
    for (int y = 30; y < 34; y++)
        for (int x = 0; x < 320; x++)
            demo_fg_buf[y * 320 + x] = demo_rgb565(45, 212, 191);
    /* cards */
    int cards[3][4] = { {16, 50, 140, 78}, {172, 50, 132, 78}, {16, 142, 288, 40} };
    for (int c = 0; c < 3; c++) {
        for (int y = cards[c][1]; y < cards[c][1] + cards[c][3]; y++)
            for (int x = cards[c][0]; x < cards[c][0] + cards[c][2]; x++)
                demo_fg_buf[y * 320 + x] = demo_rgb565(26, 36, 58);
    }
    /* gauge ring */
    for (int y = 50; y < 128; y++) {
        for (int x = 172; x < 304; x++) {
            int dx = x - 238, dy = y - 89;
            int d2 = dx * dx + dy * dy;
            if (d2 > 28 * 28 && d2 < 40 * 40) {
                int ang = (dx > 0) ? 1 : 0;
                demo_fg_buf[y * 320 + x] = demo_rgb565(ang ? 96 : 59, ang ? 165 : 130, 250);
            }
        }
    }
    /* slider */
    for (int y = 204; y < 212; y++)
        for (int x = 16; x < 304; x++)
            demo_fg_buf[y * 320 + x] = demo_rgb565(38, 50, 74);
    for (int y = 204; y < 212; y++)
        for (int x = 16; x < 186; x++)
            demo_fg_buf[y * 320 + x] = demo_rgb565(37, 99, 235);
    for (int y = 196; y < 220; y++)
        for (int x = 178; x < 202; x++) {
            int dx = x - 190, dy = y - 208;
            if (dx * dx + dy * dy < 81)
                demo_fg_buf[y * 320 + x] = demo_rgb565(226, 232, 240);
        }
    /* bottom bar */
    for (int y = 226; y < 240; y++)
        for (int x = 0; x < 320; x++)
            demo_fg_buf[y * 320 + x] = demo_rgb565(17, 24, 39);
}

/* Events from Landmanles arrive in the surface's own 0..319 / 0..239 space. */
static void demo_foreign_input(lm_surface* s, float x, float y, int down,
                               int pressed, int released, float wheel, void* user) {
    (void)s; (void)wheel; (void)user;
    demo_fg_down = down;
    demo_fg_x = x;
    demo_fg_y = y;
    if (pressed) demo_fg_pressed++;
    if (released) demo_fg_released++;
}

#if defined(__cplusplus) && defined(LM_DEMO_MAIN)
} /* extern "C" */
} /* namespace landmanles */
using namespace landmanles;
#define LM_NS_CLOSED 1
#endif

int main(int argc, char** argv) {
    const char* font_arg = argc > 1 ? argv[1] : NULL;
    demo_ctx = lm_create(NULL, 0);
    if (!demo_ctx) {
        printf("lm_create failed\n");
        return 1;
    }
    if (!lm_load(demo_ctx, demo_html, demo_css)) {
        printf("lm_load failed\n");
        return 2;
    }
    lm_on(demo_ctx, "nav", demo_nav, NULL);
    lm_on(demo_ctx, "tab", demo_tab, NULL);
    lm_on(demo_ctx, "theme", demo_theme, NULL);
    lm_on(demo_ctx, "refresh", demo_refresh, NULL);
    lm_on(demo_ctx, "alerts", demo_alerts, NULL);
    lm_on(demo_ctx, "wipe", demo_wipe, NULL);
    lm_on(demo_ctx, "mode_changed", demo_mode_changed, NULL);
    lm_on(demo_ctx, "bright_changed", demo_bright_changed, NULL);
    lm_on(demo_ctx, "notify_changed", demo_notify_changed, NULL);
    lm_on(demo_ctx, "auto_changed", demo_auto_changed, NULL);
    lm_on(demo_ctx, "apply", demo_apply, NULL);
    lm_on(demo_ctx, "reset", demo_reset, NULL);
    lm_on(demo_ctx, "open_restart", demo_open_restart, NULL);
    lm_on(demo_ctx, "cancel_restart", demo_cancel_restart, NULL);
    lm_on(demo_ctx, "confirm_restart", demo_confirm_restart, NULL);
    lm_on(demo_ctx, "tree_toggle", demo_tree_toggle, NULL);

    /* Graphics Lab: bind a procedurally generated logo to <img>, load a TTF. */
    demo_build_logo();
    lm_set_image(demo_ctx, lm_by_id(demo_ctx, "demo_logo"), demo_logo_px, 64, 64);
    if (!demo_load_default_font(font_arg) && !font_arg)
        printf("TTF: no font found (pass a .ttf path as the first argument, "
               "or set LM_DEMO_FONT); using the built-in bitmap font\n");

    demo_build_wall();
    int cjk_font_ok = demo_load_global_cjk();
    if (cjk_font_ok)
        printf("global TTF: loaded wqy-microhei.ttc (%d global font(s))\n",
               lm_ttf_global_count());
    else
        printf("global TTF: CJK font not found, skipping\n");

    printf("Landmanles %d.%d.%d demo  viewport=%dx%d  html=%d bytes  css=%d bytes\n",
           LM_VERSION_MAJOR, LM_VERSION_MINOR, LM_VERSION_PATCH,
           DEMO_W, DEMO_H,
           (int)lm_strlen_(demo_html), (int)lm_strlen_(demo_css));

    /* 01. initial overview page */
    demo_idle(demo_ctx, 4);
    demo_shot("demo_01_overview.png");

    /* 02. hover sidebar navigation (:hover transition) */
    demo_hover(demo_ctx, lm_by_id(demo_ctx, "n2"));
    demo_shot("demo_02_hover.png");

    /* 03. switch to analytics page */
    demo_click(demo_ctx, lm_by_id(demo_ctx, "n2"));
    demo_idle(demo_ctx, 1);
    demo_shot("demo_03_analytics.png");

    /* 04. back to overview and switch chart to week view */
    demo_click(demo_ctx, lm_by_id(demo_ctx, "n1"));
    demo_idle(demo_ctx, 1);
    demo_click(demo_ctx, lm_by_id(demo_ctx, "tab_week"));
    demo_idle(demo_ctx, 1);
    demo_shot("demo_04_week.png");
    demo_click(demo_ctx, lm_by_id(demo_ctx, "tab_live"));

    /* 05. scroll the main area to reveal the form, then open the dropdown and select the second item */
    demo_wheel_at(demo_ctx, 700.0f, 520.0f, 15.0f);
    demo_idle(demo_ctx, 1);
    demo_click(demo_ctx, lm_by_id(demo_ctx, "mode"));
    demo_shot("demo_05_select.png");
    {
        lm_rect sr = lm_rect_of(lm_by_id(demo_ctx, "mode"));
        demo_click_xy(demo_ctx, sr.x + 40.0f, sr.y + sr.h + 4.0f + 34.0f + 17.0f);
        demo_idle(demo_ctx, 1);
    }

    /* 06. open modal confirm dialog */
    demo_click(demo_ctx, lm_by_id(demo_ctx, "btn_restart"));
    demo_idle(demo_ctx, 1);
    demo_shot("demo_06_modal.png");
    demo_click(demo_ctx, lm_by_id(demo_ctx, "btn_cancel_modal"));
    demo_idle(demo_ctx, 1);

    /* 07. apply settings and show a toast */
    demo_click(demo_ctx, lm_by_id(demo_ctx, "btn_apply"));
    demo_idle(demo_ctx, 1);
    demo_shot("demo_07_toast.png");

    /* 08. settings page: reset main-area scroll, then test radio, text input and switch */
    demo_click(demo_ctx, lm_by_id(demo_ctx, "n5"));
    demo_wheel_at(demo_ctx, 700.0f, 400.0f, -40.0f);
    demo_idle(demo_ctx, 1);
    demo_shot("demo_08_settings.png");
    demo_click(demo_ctx, lm_by_id(demo_ctx, "r_light"));
    demo_click(demo_ctx, lm_by_id(demo_ctx, "profile_name"));
    demo_type(demo_ctx, " (ops)");
    demo_click(demo_ctx, lm_by_id(demo_ctx, "pref_notify"));
    demo_idle(demo_ctx, 1);
    demo_shot("demo_09_settings_edit.png");

    /* 09. devices page: wheel-scroll the inner table */
    demo_click(demo_ctx, lm_by_id(demo_ctx, "n3"));
    demo_idle(demo_ctx, 1);
    demo_wheel_at(demo_ctx, 700.0f, 460.0f, 5.0f);
    demo_idle(demo_ctx, 1);
    demo_shot("demo_10_devices_scroll.png");

    /* 10. component gallery */
    demo_click(demo_ctx, lm_by_id(demo_ctx, "n6"));
    demo_idle(demo_ctx, 1);
    demo_shot("demo_11_gallery.png");

    /* 11. dark theme + back to overview */
    demo_click(demo_ctx, lm_by_id(demo_ctx, "btn_theme"));
    demo_idle(demo_ctx, 1);
    demo_click(demo_ctx, lm_by_id(demo_ctx, "n1"));
    demo_idle(demo_ctx, 2);
    demo_shot("demo_12_dark.png");

    /* 12. Mission Control page (dark theme) */
    demo_click(demo_ctx, lm_by_id(demo_ctx, "n7"));
    demo_idle(demo_ctx, 2);
    demo_shot("demo_13_mission.png");

    /* 13. live telemetry tick + light theme on the mission page */
    demo_mission_tick(demo_ctx, 1);
    demo_click(demo_ctx, lm_by_id(demo_ctx, "btn_theme"));
    demo_idle(demo_ctx, 2);
    demo_shot("demo_14_mission_light.png");

    /* 14. second live tick + hover a KPI card */
    demo_mission_tick(demo_ctx, 2);
    demo_idle(demo_ctx, 1);
    demo_hover(demo_ctx, lm_by_id(demo_ctx, "mission_stat1"));
    demo_shot("demo_15_mission_live.png");

    /* 15. graphics lab: glassmorphism, task tree, image, TrueType text */
    demo_click(demo_ctx, lm_by_id(demo_ctx, "n8"));
    demo_idle(demo_ctx, 2);
    for (int i = 0; i < LM_MAX_TOASTS; i++) {
        demo_ctx->toasts[i].text = NULL;
        demo_ctx->toasts[i].life = 0.0f;
    }
    demo_idle(demo_ctx, 1);
    demo_shot("demo_16_graphics.png");

    /* 16. multi-window namespaces: three fully independent lm_ctx "windows".
     *     Each window has its own arena / style table / input.  The middle
     *     one simulates a crash: it is quarantined and drawn as a hatched
     *     placeholder while the other two keep rendering normally. */
    {
        static uint32_t wm_out[DEMO_W * DEMO_H];
        static const char* wm_css =
            "body{margin:0;background:#0b1220;color:#e5e7eb;font-size:13px;}\n"
            ".win{display:flex;flex-direction:column;}\n"
            ".bar{display:flex;justify-content:space-between;align-items:center;padding:12px 14px;color:#fff;}\n"
            ".bar b{font-size:14px;}\n"
            ".bar small{font-size:10px;opacity:0.72;}\n"
            ".body{padding:12px;display:flex;flex-direction:column;gap:10px;}\n"
            ".kpi{display:flex;justify-content:space-between;align-items:center;background:#16213a;border-radius:8px;padding:10px 12px;}\n"
            ".kpi small{color:#9aa7bd;font-size:11px;}\n"
            ".kpi b{font-size:20px;}\n"
            ".cap{color:#7d8aa3;font-size:11px;line-height:1.5;}\n"
            ".grid{display:grid;grid-template-columns:1fr 1fr;gap:8px;}\n"
            ".tile{height:74px;border-radius:8px;display:flex;flex-direction:column;justify-content:flex-end;padding:8px;color:#fff;}\n"
            ".tile b{font-size:22px;}\n"
            ".tile small{font-size:10px;opacity:0.85;}\n";
        static const char* wm_a_html =
            "<html><body><div class=\"win\">"
            "<div class=\"bar\" style=\"background:#0f766e\"><b>Telemetry</b>"
            "<small>ns://telemetry</small></div><div class=\"body\">"
            "<div class=\"kpi\"><small>CPU load</small><b>37%</b></div>"
            "<div class=\"kpi\"><small>Memory</small><b>61%</b></div>"
            "<div class=\"kpi\"><small>Uptime</small><b>14d</b></div>"
            "<progress value=\"37\" max=\"100\"></progress>"
            "<progress value=\"61\" max=\"100\"></progress>"
            "<div class=\"cap\">Own arena, own style table, own input state.</div>"
            "</div></div></body></html>";
        static const char* wm_b_html =
            "<html><body><div class=\"win\">"
            "<div class=\"bar\" style=\"background:#b45309\"><b>Incidents</b>"
            "<small>ns://incidents</small></div><div class=\"body\">"
            "<div class=\"kpi\"><small>Open alerts</small><b>3</b></div>"
            "<div class=\"kpi\"><small>Paging</small><b>1</b></div>"
            "<div class=\"kpi\"><small>Resolved today</small><b>12</b></div>"
            "<div class=\"cap\">This window crashed (simulated). Its context was "
            "released; neighbours are unaffected.</div>"
            "</div></div></body></html>";
        static const char* wm_c_html =
            "<html><body><div class=\"win\">"
            "<div class=\"bar\" style=\"background:#6d28d9\"><b>Gallery</b>"
            "<small>ns://gallery</small></div><div class=\"body\">"
            "<div class=\"grid\">"
            "<div class=\"tile\" style=\"background:#7c3aed\"><b>Aa</b><small>accent</small></div>"
            "<div class=\"tile\" style=\"background:#0891b2\"><b>Bb</b><small>cyan</small></div>"
            "<div class=\"tile\" style=\"background:#be185d\"><b>Cc</b><small>rose</small></div>"
            "<div class=\"tile\" style=\"background:#15803d\"><b>Dd</b><small>green</small></div>"
            "<div class=\"tile\" style=\"background:#c2410c\"><b>Ee</b><small>orange</small></div>"
            "<div class=\"tile\" style=\"background:#1d4ed8\"><b>Ff</b><small>blue</small></div>"
            "</div><div class=\"cap\">Same API as the big app, but every window is "
            "an isolated namespace.</div>"
            "</div></div></body></html>";
        lm_rect wm_frames[3] = {
            { 24.0f, 24.0f, 370.0f, 752.0f },
            { 414.0f, 24.0f, 370.0f, 752.0f },
            { 804.0f, 24.0f, 370.0f, 752.0f }
        };
        lm_window_manager* wm = lm_wm_create(wm_out, DEMO_W, DEMO_H, DEMO_W);
        demo_check(wm != NULL, "wm create");
        if (wm) {
            lm_wm_set_background_image(wm, demo_wall_px, 480, 300);
            int wa = lm_wm_add(wm, "Telemetry", wm_frames[0], wm_a_html, wm_css, NULL, 0, 0, 0);
            int wb = lm_wm_add(wm, "Incidents", wm_frames[1], wm_b_html, wm_css, NULL, 0, 0, 0);
            int wc = lm_wm_add(wm, "Gallery", wm_frames[2], wm_c_html, wm_css, NULL, 0, 0, 0);
            demo_check(wa >= 0 && wb >= 0 && wc >= 0, "wm add 3 windows");
            demo_check(lm_wm_healthy(wm) == 3, "wm 3 windows healthy");
            lm_wm_fault(wm, wb);
            demo_check(lm_wm_healthy(wm) == 2, "fault quarantines exactly one window");
            demo_check(wm->wins[wa].ctx != NULL && wm->wins[wc].ctx != NULL,
                       "healthy windows keep their ctx");
            demo_check(wm->wins[wb].faulted && wm->wins[wb].ctx == NULL,
                       "faulted window released its ctx");
            {
                lm_input wm_in;
                lm_input_begin(&wm_in, DEMO_W, DEMO_H);
                lm_input_mouse(&wm_in, 300.0f, 400.0f); /* hover window #0 */
                for (int f = 0; f < 3; f++) lm_wm_frame(wm, &wm_in, 1.0f / 60.0f);
            }
            demo_check(wm_out[30 * DEMO_W + 30] == 0x0F766EFFu,
                       "window #0 painted real content");
            demo_check(wm_out[400 * DEMO_W + 415] == 0xC0392BFFu,
                       "faulted window shows recovery card border");
            demo_check(wm_out[400 * DEMO_W + 830] != 0x0E1018FFu,
                       "window #2 still paints after neighbour fault");
            demo_check(wm_out[790 * DEMO_W + 1195] != 0x0E1018FFu,
                       "wallpaper covers the desktop");
            lm_host_write_png("demo_17_windows.png", wm_out, DEMO_W, DEMO_H);
            /* click "Restart" on the recovery card: the window comes back */
            {
                lm_rect panel, br, bc;
                lm__recovery_rects(wm->wins[wb].frame, &panel, &br, &bc);
                lm_input ri;
                lm_input_begin(&ri, DEMO_W, DEMO_H);
                lm_input_mouse(&ri, br.x + br.w * 0.5f, br.y + br.h * 0.5f);
                lm_input_button(&ri, 0, 1);
                lm_wm_frame(wm, &ri, 1.0f / 60.0f);
            }
            demo_check(lm_wm_healthy(wm) == 3, "recovery card Restart revives the window");
            demo_check(wm->wins[wb].ctx != NULL, "revived window has a fresh ctx");
            /* click "Close" on a newly faulted window: it is hidden, not killed */
            lm_wm_fault(wm, wa);
            {
                lm_rect panel, br, bc;
                lm__recovery_rects(wm->wins[wa].frame, &panel, &br, &bc);
                lm_input ci;
                lm_input_begin(&ci, DEMO_W, DEMO_H);
                lm_input_mouse(&ci, bc.x + bc.w * 0.5f, bc.y + bc.h * 0.5f);
                lm_input_button(&ci, 0, 1);
                lm_wm_frame(wm, &ci, 1.0f / 60.0f);
            }
            demo_check(wm->wins[wa].visible == 0, "recovery card Close hides the window");
            lm_wm_destroy(wm);
        }
    }

    /* 17. task namespace (task::add): two processes tiled with SPLIT_H plus a
     *     HUD process composited on top as OVERLAY.  Each task is its own
     *     namespace and may choose its own internal resolution (AUTO here). */
    {
        static uint32_t task_out[DEMO_W * DEMO_H];
        static const char* task_css =
            "body{margin:0;background:#0b1220;color:#e5e7eb;font-size:13px;}\n"
            ".bar{display:flex;justify-content:space-between;align-items:center;padding:14px 16px;color:#fff;}\n"
            ".bar b{font-size:15px;}\n"
            ".bar small{font-size:10px;opacity:0.72;}\n"
            ".body{padding:14px;display:flex;flex-direction:column;gap:12px;}\n"
            ".cap{color:#8b98b0;font-size:12px;line-height:1.55;}\n"
            ".kpi{display:flex;justify-content:space-between;align-items:center;background:#16213a;border-radius:8px;padding:12px 14px;}\n"
            ".kpi small{color:#9aa7bd;font-size:11px;}\n"
            ".kpi b{font-size:20px;}\n"
            ".row{display:flex;gap:8px;align-items:center;}\n"
            ".cjk{display:block;height:36px;color:#c7b3ff;}\n"
            "button{background:#2563eb;color:#fff;border:0;border-radius:8px;padding:9px 14px;flex:1;}\n"
            ".grid{display:grid;grid-template-columns:1fr 1fr;gap:10px;}\n"
            ".tile{background:#16213a;border-radius:8px;padding:12px;}\n"
            ".tile small{color:#9aa7bd;font-size:11px;display:block;margin-bottom:4px;}\n"
            ".tile b{font-size:24px;display:block;}\n"
            ".hud{display:flex;justify-content:space-between;align-items:center;"
            "padding:0 18px;height:80px;background:#0b1220;border:2px solid #3b82f6;}\n"
            ".hud b{font-size:15px;}\n"
            ".hud small{color:#8b98b0;font-size:11px;}\n";
        static const char* task_a_html =
            "<html><body>"
            "<div class=\"bar\" style=\"background:#0f766e\"><b>Task 01 / HMI</b>"
            "<small>600x800 auto</small></div><div class=\"body\">"
            "<div class=\"cap\">Split-screen process. Pointer events are routed by "
            "hit-testing, so each task only sees its own input.</div>"
            "<div class=\"kpi\"><small>Setpoint</small><b>1200 rpm</b></div>"
            "<progress value=\"60\" max=\"100\"></progress>"
            "<div class=\"kpi\"><small>Temperature</small><b>42 C</b></div>"
            "<progress value=\"42\" max=\"100\"></progress>"
            "<div class=\"row\"><button>Start</button><button>Stop</button></div>"
            "<div class=\"kpi\"><small>Status</small><b>Running</b></div>"
            "</div></body></html>";
        static const char* task_b_html =
            "<html><body>"
            "<div class=\"bar\" style=\"background:#6d28d9\"><b>Task 02 / Graphs</b>"
            "<small>600x800 auto</small></div><div class=\"body\">"
            "<div class=\"cap\">Second process on the same screen with its own arena. "
            "Layout modes: SPLIT_H, SPLIT_V, TILE, OVERLAY, FIXED.</div>"
            "<div class=\"grid\">"
            "<div class=\"tile\"><small>CPU</small><b>37%</b></div>"
            "<div class=\"tile\"><small>NET</small><b>1.2M</b></div>"
            "<div class=\"tile\"><small>I/O</small><b>8.4K</b></div>"
            "<div class=\"tile\"><small>IRQ</small><b>22</b></div>"
            "</div><progress value=\"37\" max=\"100\"></progress>"
            "<progress value=\"72\" max=\"100\"></progress>"
            "<div class=\"row\">"
            "<icon name=\"cpu\" style=\"width:18px;height:18px\"></icon>"
            "<icon name=\"activity\" style=\"width:26px;height:26px\"></icon>"
            "<icon name=\"globe\" style=\"width:34px;height:34px\"></icon>"
            "<icon name=\"rocket\" style=\"width:42px;height:42px\"></icon>"
            "<small class=\"cap\">icon sizes</small></div>"
            "<ttf class=\"cjk\" size=\"20\">"
            "\345\205\250\345\261\200\345\255\227\344\275\223\072\040"
            "\344\270\255\346\226\207\346\265\213\350\257\225"
            "</ttf>"
            "<div class=\"cap\">A faulted task shows a recovery card while the "
            "others keep rendering.</div>"
            "</div></body></html>";
        static const char* task_hud_html =
            "<html><body><div class=\"hud\"><b>task::add</b>"
            "<small>3 processes | split-screen + overlay | resolution auto</small>"
            "<small>healthy 3/3</small></div></body></html>";
        lm_task_screen* ts = lm_task_create(task_out, DEMO_W, DEMO_H, DEMO_W);
        demo_check(ts != NULL, "task screen create");
        if (ts) {
            int ta = lm_task_add(ts, "hmi", task_a_html, task_css, BG_TASK_SPLIT_H, (lm_rect){0, 0, 0, 0});
            int tb = lm_task_add(ts, "graphs", task_b_html, task_css, BG_TASK_SPLIT_H, (lm_rect){0, 0, 0, 0});
            int th = lm_task_add(ts, "hud", task_hud_html, task_css, BG_TASK_OVERLAY,
                                 (lm_rect){0, 720, 1200, 80});
            demo_check(ta >= 0 && tb >= 0 && th >= 0, "task::add 3 processes");
            demo_check(lm_task_healthy(ts) == 3, "task 3 processes healthy");
            demo_check((int)lm_task_rect(ts, ta).x == 0 &&
                       (int)lm_task_rect(ts, ta).w == 600, "split left is 600 wide");
            demo_check((int)lm_task_rect(ts, tb).x == 600 &&
                       (int)lm_task_rect(ts, tb).w == 600, "split right starts at 600");
            demo_check((int)lm_task_rect(ts, th).y == 720, "overlay HUD keeps its frame");
            lm_task_set_resolution(ts, ta, 300, 400);
            demo_check(ts->tasks[ta].res_w == 300 && ts->tasks[ta].res_h == 400,
                       "task resolution is adjustable");
            lm_task_set_resolution(ts, ta, 0, 0); /* back to auto */
            demo_check(ts->tasks[ta].res_w == 0, "task resolution auto-detects by default");
            {
                lm_input t_in;
                lm_input_begin(&t_in, DEMO_W, DEMO_H);
                lm_input_mouse(&t_in, 650.0f, 300.0f);
                for (int f = 0; f < 2; f++) lm_task_frame(ts, &t_in, 1.0f / 60.0f);
            }
            demo_check(lm_task_hit(ts, 650.0f, 300.0f) == tb, "hit-test picks the right task");
            demo_check(lm_task_hit(ts, 650.0f, 760.0f) == th, "overlay HUD wins on top");
            demo_check(task_out[10 * DEMO_W + 10] != 0x0E1018FFu, "split task 01 painted");
            demo_check(task_out[10 * DEMO_W + 610] != 0x0E1018FFu, "split task 02 painted");
            demo_check(task_out[720 * DEMO_W + 600] == 0x3B82F6FFu,
                       "overlay HUD painted above split tasks");
            lm_host_write_png("demo_18_tasks.png", task_out, DEMO_W, DEMO_H);
            /* fault one process: only that tile is quarantined */
            lm_task_fault(ts, tb);
            demo_check(lm_task_healthy(ts) == 2, "task fault leaves 2 healthy");
            {
                lm_input t_in;
                lm_input_begin(&t_in, DEMO_W, DEMO_H);
                lm_task_frame(ts, &t_in, 1.0f / 60.0f);
            }
            demo_check(task_out[400 * DEMO_W + 601] == 0xC0392BFFu,
                       "faulted task shows recovery card border");
            demo_check(task_out[10 * DEMO_W + 10] != 0x0E1018FFu,
                       "neighbour task still renders after fault");
            /* click Restart on the recovery card of the faulted process */
            {
                lm_rect panel, br, bc;
                lm__recovery_rects(ts->tasks[tb].frame, &panel, &br, &bc);
                lm_input ri;
                lm_input_begin(&ri, DEMO_W, DEMO_H);
                lm_input_mouse(&ri, br.x + br.w * 0.5f, br.y + br.h * 0.5f);
                lm_input_button(&ri, 0, 1);
                lm_task_frame(ts, &ri, 1.0f / 60.0f);
            }
            demo_check(lm_task_healthy(ts) == 3, "task recovery card restarts the process");
            demo_check(ts->tasks[tb].ctx != NULL, "restarted task has a fresh ctx");
            if (cjk_font_ok)
                demo_check(lm_ttf_global_count() >= 1,
                           "global TTF registered for all namespaces");
            if (cjk_font_ok) {
                int h0 = lm_ttf_glyph_cache_hits();
                demo_check(lm_ttf_glyph_cache_misses() > 0,
                           "CJK glyphs rasterized on demand");
                {
                    lm_input ci;
                    lm_input_begin(&ci, DEMO_W, DEMO_H);
                    for (int f = 0; f < 2; f++) lm_task_frame(ts, &ci, 1.0f / 60.0f);
                }
                demo_check(lm_ttf_glyph_cache_hits() > h0,
                           "LRU glyph cache serves repeated frames");
            }
            /* task::get / task::kill + mini command runner */
            {
                lm_task_info ti[8];
                int tn = lm_task_get(ts, ti, 8);
                demo_check(tn == 3, "task::get lists 3 tasks");
                demo_check(ti[0].index == ta && ti[1].index == tb && ti[2].index == th,
                           "task::get reports task numbers");
                demo_check(lm__cmd_streq(ti[0].name, "hmi") &&
                           lm__cmd_streq(ti[1].name, "graphs") &&
                           lm__cmd_streq(ti[2].name, "hud"), "task::get reports names");
                demo_check(ti[0].uptime > 0.0f, "task::get reports running time");
                demo_check(ti[0].running == 1 && ti[2].running == 1,
                           "task::get reports running state");
                int kk = lm_task_kill_name(ts, "hud");
                demo_check(kk == th, "task::kill closes the named namespace");
                demo_check(lm_task_get(ts, ti, 8) == 2, "task::get count drops after kill");
                demo_check(ts->tasks[th].ctx == NULL, "killed namespace releases its ctx");
                demo_check(lm_task_kill_name(ts, "ghost") == -1,
                           "task::kill unknown name -> -1");
            }
            {
                demo_cmd_calls = 0;
                demo_cmd_last[0] = 0;
                demo_check(lm_cmd_bind("log", demo_cmd_cb, NULL) == 0,
                           "cmd_bind registers a handler");
                int dn = lm_lvgl_run("log(hello);log(\"world 42\");nope();");
                demo_check(dn == 2, "lm_lvgl_run executes ;-separated known commands");
                demo_check(demo_cmd_calls == 2, "lm_lvgl_run invokes each handler once");
                demo_check(lm__cmd_streq(demo_cmd_last, "world 42"),
                           "lm_lvgl_run unquotes the last argument");
                demo_check(lm_cmd_unbind("log") == 0, "cmd_unbind removes a handler");
                demo_check(lm_lvgl_run("log(x);") == 0, "unbound command is skipped");
            }
            lm_task_destroy(ts);
        }
    }

    /* 18. Chinese rendering test: global CJK TrueType, on-demand glyphs + LRU */
    if (cjk_font_ok) {
        static uint32_t cn_out[DEMO_W * DEMO_H];
        static uint8_t cn_mem[4u * 1024u * 1024u];
        static const char* cn_css =
            "body{margin:0;background:#0b1220;color:#e5e7eb;}\n"
            ".page{padding:36px 40px;}\n"
            ".tt{display:block;}\n"
            ".h1{height:60px;color:#f8fafc;}\n"
            ".sub{height:30px;color:#94a3b8;}\n"
            ".grid{display:grid;grid-template-columns:1fr 1fr 1fr 1fr;gap:16px;margin-top:26px;}\n"
            ".card{background:#141f36;border:1px solid #22304d;border-radius:12px;padding:16px;}\n"
            ".k{height:22px;color:#94a3b8;}\n"
            ".v{height:40px;color:#e2e8f0;}\n"
            ".sz{display:flex;gap:18px;align-items:flex-end;margin-top:26px;}\n"
            ".sbox{width:150px;}\n"
            ".s18{height:24px;color:#93c5fd;}\n"
            ".s26{height:34px;color:#6ee7b7;}\n"
            ".s36{height:46px;color:#fbbf24;}\n"
            ".s50{height:64px;color:#f472b6;}\n"
            ".poem{background:#141f36;border:1px solid #22304d;border-radius:12px;padding:18px;margin-top:26px;}\n"
            ".p1{height:34px;color:#cbd5e1;}\n"
            ".foot{height:20px;color:#64748b;margin-top:22px;}\n"
            ;
        static const char* cn_html =
            "<html><body><div class=\"page\"><ttf class=\"tt h1\" size=\"44\">\344\270\255\346\226\207"
            "\346\270\262\346\237\223\346\265\213\350\257\225</ttf><ttf class=\"tt sub\" size=\"18\">\345\205\250"
            "\345\261\200 TrueType \345\255\227\344\275\223 | \346\214\211\351\234\200\345\205\211\346\240\205"
            "\345\214\226 + LRU \347\274\223\345\255\230</ttf><div class=\"grid\"><div class=\"card\"><ttf class="
            "\"tt k\" size=\"17\">\346\270\251\345\272\246</ttf><ttf class=\"tt v\" size=\"30\">42 C</ttf></div><"
            "div class=\"card\"><ttf class=\"tt k\" size=\"17\">\345\216\213\345\212\233</ttf><ttf class=\"tt v\""
            " size=\"30\">101 kPa</ttf></div><div class=\"card\"><ttf class=\"tt k\" size=\"17\">\351\200\237"
            "\345\272\246</ttf><ttf class=\"tt v\" size=\"30\">1280 rpm</ttf></div><div class=\"card\"><ttf class"
            "=\"tt k\" size=\"17\">\347\212\266\346\200\201</ttf><ttf class=\"tt v\" size=\"30\">\350\277\220"
            "\350\241\214\344\270\255</ttf></div></div><div class=\"sz\"><div class=\"sbox\"><ttf class=\"tt s18"
            "\" size=\"18\">\344\270\255\346\226\207</ttf></div><div class=\"sbox\"><ttf class=\"tt s26\" size=\""
            "26\">\344\270\255\346\226\207</ttf></div><div class=\"sbox\"><ttf class=\"tt s36\" size=\"36\">"
            "\344\270\255\346\226\207</ttf></div><div class=\"sbox\"><ttf class=\"tt s50\" size=\"50\">"
            "\344\270\255\346\226\207</ttf></div></div><div class=\"poem\"><ttf class=\"tt p1\" size=\"24\">"
            "\346\260\270\345\222\214\344\271\235\345\271\264\357\274\214\345\262\201\345\234\250\347\231\270"
            "\344\270\221\357\274\214\346\232\256\346\230\245\344\271\213\345\210\235\357\274\214\344\274\232"
            "\344\272\216\344\274\232\347\250\275\345\261\261\351\230\264\344\271\213\345\205\260\344\272\255"
            "\343\200\202</ttf></div><ttf class=\"tt foot\" size=\"14\">demo_19 | TrueType CJK | on-demand glyphs"
            " + LRU cache</ttf></div></body></html>"
            ;
        lm_ctx* cn = lm_create(cn_mem, sizeof(cn_mem));
        demo_check(cn != NULL, "CJK test context");
        if (cn) {
            demo_check(lm_load(cn, cn_html, cn_css), "CJK page builds");
            lm_set_viewport(cn, DEMO_W, DEMO_H);
            {
                lm_input cn_in;
                lm_input_begin(&cn_in, DEMO_W, DEMO_H);
                int h0 = lm_ttf_glyph_cache_hits();
                lm_frame(cn, &cn_in, 1.0f / 60.0f, cn_out, DEMO_W, DEMO_H, DEMO_W);
                lm_frame(cn, &cn_in, 1.0f / 60.0f, cn_out, DEMO_W, DEMO_H, DEMO_W);
                demo_check(lm_ttf_glyph_cache_hits() > h0, "CJK glyphs cached across frames");
            }
            {
                int ink = 0;
                for (int y = 40; y < 100; y++)
                    for (int x = 40; x < 700; x++)
                        if (cn_out[y * DEMO_W + x] != 0x0B1220FFu) ink++;
                demo_check(ink > 300, "CJK title draws real glyph pixels");
            }
            lm_host_write_png("demo_19_chinese.png", cn_out, DEMO_W, DEMO_H);
            lm_destroy(cn);
        }
    }

    /* 19. foreign GUI bridge: an LVGL-style RGB565 framebuffer fused into a
     *     Landmanles window, with pointer events mapped back into its own space. */
    {
        static uint32_t fg_out[DEMO_W * DEMO_H];
        static const char* fg_css =
            "body{margin:0;background:#0b1220;color:#e5e7eb;font-size:13px;}\n"
            ".bar{display:flex;justify-content:space-between;align-items:center;"
            "padding:14px 16px;background:#0f766e;color:#fff;}\n"
            ".bar b{font-size:15px;}\n"
            ".bar small{font-size:10px;opacity:0.75;}\n"
            ".body{padding:16px;}\n"
            ".cap{color:#8b98b0;font-size:12px;line-height:1.55;width:1000px;}\n"
            ".hint{margin-top:8px;color:#60a5fa;font-size:12px;}\n";
        static const char* fg_html =
            "<html><body><div class=\"bar\"><b>Foreign GUI bridge</b>"
            "<small>LVGL / emWin / RGB565</small></div>"
            "<div class=\"body\"><div class=\"cap\">The panel below is a foreign "
            "320x240 RGB565 framebuffer rendered outside Landmanles, scaled 2x and fused "
            "into this window. Clicks are mapped back into 320x240 input space, so an "
            "LVGL indev driver receives native coordinates.</div>"
            "<div class=\"hint\">pointer: click the gauge area</div></div>"
            "</body></html>";
        lm_window_manager* fwm = lm_wm_create(fg_out, DEMO_W, DEMO_H, DEMO_W);
        demo_check(fwm != NULL, "foreign wm create");
        if (fwm) {
            lm_wm_set_background_image(fwm, demo_wall_px, 480, 300);
            int wi = lm_wm_add(fwm, "Host", (lm_rect){48, 40, 1104, 720},
                               fg_html, fg_css, NULL, 0, 0, 0);
            static lm_surface fg_surf;
            demo_build_foreign();
            lm_surface_init(&fg_surf, demo_fg_buf, 320, 240, 320, BG_SURF_RGB565);
            lm_surface_set_rect(&fg_surf, (lm_rect){48, 176, 640, 480});
            lm_surface_set_owner(&fg_surf, wi);
            lm_surface_on_input(&fg_surf, demo_foreign_input, NULL);
            demo_check(lm_wm_add_surface(fwm, &fg_surf) == 0, "surface fused into window");
            {
                lm_input fi;
                lm_input_begin(&fi, DEMO_W, DEMO_H);
                lm_input_mouse(&fi, 416.0f, 456.0f); /* centre of the surface */
                lm_input_button(&fi, 0, 1);
                lm_wm_frame(fwm, &fi, 1.0f / 60.0f);
            }
            demo_check(demo_fg_pressed == 1, "foreign toolkit got the press");
            demo_check(demo_fg_x > 150.0f && demo_fg_x < 170.0f &&
                       demo_fg_y > 110.0f && demo_fg_y < 130.0f,
                       "pointer mapped into 320x240 space");
            {
                uint16_t v = demo_fg_buf[0];
                uint32_t er = ((v >> 11) & 31u) * 255u / 31u;
                uint32_t eg = ((v >> 5) & 63u) * 255u / 63u;
                uint32_t eb = (v & 31u) * 255u / 31u;
                uint32_t want = (er << 24) | (eg << 16) | (eb << 8) | 0xFFu;
                demo_check(fg_out[216 * DEMO_W + 96] == want,
                           "RGB565 converted at the surface origin");
            }
            demo_check(fg_out[100 * DEMO_W + 100] != 0x0E1018FFu,
                       "host window paints around the surface");
            lm_host_write_png("demo_20_foreign.png", fg_out, DEMO_W, DEMO_H);
            lm_wm_destroy(fwm);
        }
    }

    /* 20. task manager: a translucent overlay window that lists every namespace
     *     and is controlled by multi-command lm_lvgl_run() scripts. */
    {
        static uint32_t tm_out[DEMO_W * DEMO_H];
        static const char* tm_app_css =
            "body{margin:0;background:#0b1220;color:#dbe6f5;font-size:12px;}\n"
            ".app{padding:18px;}\n"
            ".hdr{display:flex;justify-content:space-between;align-items:center;margin-bottom:14px;}\n"
            ".t{font-size:18px;font-weight:700;color:#f8fafc;}\n"
            ".pill{background:#13233d;color:#7dd3fc;border:1px solid #1e3a5f;"
            "border-radius:9px;padding:3px 9px;font-size:10px;}\n"
            ".hero{height:150px;background:linear-gradient(135deg,#1d4ed8,#7c3aed 55%,#db2777);"
            "border-radius:14px;margin-bottom:16px;}\n"
            ".k{color:#7c8aa5;font-size:11px;}\n"
            ".big{font-size:28px;color:#fbbf24;font-weight:700;}\n"
            ".row{display:flex;justify-content:space-between;margin-top:10px;"
            "border-top:1px solid #16233a;padding-top:10px;}\n"
            ".v{color:#e2e8f0;}\n"
            ".bar{height:10px;background:#16233a;border-radius:5px;margin-top:9px;}\n"
            ".f1{height:10px;background:#34d399;border-radius:5px;width:72%;}\n"
            ".f2{height:10px;background:#60a5fa;border-radius:5px;width:48%;}\n"
            ".f3{height:10px;background:#f59e0b;border-radius:5px;width:61%;}\n"
            ".grid{display:grid;grid-template-columns:1fr 1fr;gap:12px;margin-top:14px;}\n"
            ".cell{background:#111c30;border:1px solid #1c2c47;border-radius:10px;padding:12px;}\n";
        static const char* tm_render_html =
            "<html><body><div class=\"app\">"
            "<div class=\"hdr\"><span class=\"t\">render</span>"
            "<span class=\"pill\">60 fps</span></div>"
            "<div class=\"hero\"></div>"
            "<div class=\"row\"><span class=\"k\">frame time</span>"
            "<span class=\"v\">12.4 ms</span></div>"
            "<div class=\"row\"><span class=\"k\">triangles</span>"
            "<span class=\"v\">18,204</span></div>"
            "<div class=\"row\"><span class=\"k\">backend</span>"
            "<span class=\"v\">lmgl 2D / 3D</span></div>"
            "</div></body></html>";
        static const char* tm_graph_html =
            "<html><body><div class=\"app\">"
            "<div class=\"hdr\"><span class=\"t\">graph</span>"
            "<span class=\"pill\">live</span></div>"
            "<div class=\"k\">throughput</div>"
            "<div class=\"big\">1.92 Gbps</div>"
            "<div class=\"bar\"><div class=\"f1\"></div></div>"
            "<div class=\"bar\"><div class=\"f2\"></div></div>"
            "<div class=\"bar\"><div class=\"f3\"></div></div>"
            "<div class=\"row\"><span class=\"k\">samples</span>"
            "<span class=\"v\">4096</span></div>"
            "</div></body></html>";
        static const char* tm_hmi_html =
            "<html><body><div class=\"app\">"
            "<div class=\"hdr\"><span class=\"t\">hmi</span>"
            "<span class=\"pill\">idle</span></div>"
            "<div class=\"grid\">"
            "<div class=\"cell\"><div class=\"k\">temp</div><div class=\"big\">42 C</div></div>"
            "<div class=\"cell\"><div class=\"k\">pressure</div><div class=\"big\">101</div></div>"
            "<div class=\"cell\"><div class=\"k\">speed</div><div class=\"big\">1280</div></div>"
            "<div class=\"cell\"><div class=\"k\">health</div><div class=\"big\">99%</div></div>"
            "</div>"
            "<div class=\"row\"><span class=\"k\">device</span>"
            "<span class=\"v\">panel-a</span></div>"
            "<div class=\"row\"><span class=\"k\">link</span>"
            "<span class=\"v\">can0 / 500k</span></div>"
            "</div></body></html>";
        static const char* tm_css =
            "body{margin:0;background:#0a0f1c;color:#e6edf7;font-size:12px;}\n"
            ".panel{box-sizing:border-box;width:100%;height:600px;padding:22px 24px;"
            "border-radius:18px;border:1px solid #2a3c5e;"
            "background:linear-gradient(180deg,#121d33,#0b1424);}\n"
            ".top{display:flex;justify-content:space-between;align-items:center;}\n"
            ".ttl{font-size:20px;font-weight:700;color:#f8fafc;}\n"
            ".cnt{background:#13233d;border:1px solid #23405f;border-radius:10px;"
            "color:#7dd3fc;font-size:10px;padding:4px 9px;}\n"
            ".sub{color:#64748b;font-size:10px;margin-top:5px;}\n"
            ".list{margin-top:16px;}\n"
            ".r{display:flex;align-items:center;justify-content:space-between;height:38px;"
            "padding:0 12px;background:#0e1829;border:1px solid #1b2b45;"
            "border-radius:9px;margin-bottom:8px;}\n"
            ".num{width:26px;color:#475569;font-size:11px;}\n"
            ".nm{flex-grow:1;color:#dbe6f5;font-size:13px;font-weight:700;}\n"
            ".up{width:82px;text-align:right;color:#fbbf24;font-size:11px;}\n"
            ".st{width:78px;text-align:right;color:#34d399;font-size:10px;}\n"
            ".sep{height:1px;background:#1b2b45;margin:16px 0 14px 0;}\n"
            ".cmd{font-size:11px;color:#7dd3fc;}\n"
            ".foot{margin-top:10px;color:#64748b;font-size:10px;line-height:1.5;}\n";
        static const char* tm_html =
            "<html><body><span id=\"tm_probe\" style=\"display:none\">probe</span>"
            "<div class=\"panel\">"
            "<div class=\"top\"><span class=\"ttl\">Task Manager</span>"
            "<span class=\"cnt\" id=\"tm_count\">4 namespaces</span></div>"
            "<div class=\"sub\">landmanles :: lm_lvgl_run() :: translucent overlay</div>"
            "<div class=\"list\">"
            "<div class=\"r\"><span class=\"num\">0</span><span class=\"nm\">render</span>"
            "<span class=\"up\" id=\"tm_time0\">0.0s</span>"
            "<span class=\"st\" id=\"tm_state0\">RUN</span></div>"
            "<div class=\"r\"><span class=\"num\">1</span><span class=\"nm\">graph</span>"
            "<span class=\"up\" id=\"tm_time1\">0.0s</span>"
            "<span class=\"st\" id=\"tm_state1\">RUN</span></div>"
            "<div class=\"r\"><span class=\"num\">2</span><span class=\"nm\">hmi</span>"
            "<span class=\"up\" id=\"tm_time2\">0.0s</span>"
            "<span class=\"st\" id=\"tm_state2\">RUN</span></div>"
            "<div class=\"r\"><span class=\"num\">3</span><span class=\"nm\">taskmgr</span>"
            "<span class=\"up\" id=\"tm_time3\">0.0s</span>"
            "<span class=\"st\" id=\"tm_state3\">RUN</span></div>"
            "</div>"
            "<div class=\"sep\"></div>"
            "<div class=\"cmd\">lm_lvgl_run(\"tm_kill(graph);tm_refresh();\");</div>"
            "<div class=\"foot\">Commands: tm_open, tm_hide, tm_refresh, tm_kill(name). "
            "The panel blends at 92%, so every namespace below stays visible through it.</div>"
            "</div></body></html>";

        lm_task_screen* tms = lm_task_create(tm_out, DEMO_W, DEMO_H, DEMO_W);
        demo_check(tms != NULL, "task manager screen");
        if (tms) {
            lm_task_set_background(tms, 0x070B14FFu);
            int mr = lm_task_add(tms, "render", tm_render_html, tm_app_css,
                                 BG_TASK_FIXED, (lm_rect){ 16, 16, 580, 380 });
            int mg = lm_task_add(tms, "graph", tm_graph_html, tm_app_css,
                                 BG_TASK_FIXED, (lm_rect){ 16, 408, 580, 376 });
            int mh = lm_task_add(tms, "hmi", tm_hmi_html, tm_app_css,
                                 BG_TASK_FIXED, (lm_rect){ 608, 16, 576, 768 });
            int mm = lm_task_add(tms, "taskmgr", tm_html, tm_css,
                                 BG_TASK_OVERLAY, (lm_rect){ 326, 96, 620, 600 });
            demo_check(mr >= 0 && mg >= 0 && mh >= 0 && mm >= 0,
                       "task manager: 4 isolated namespaces");
            demo_tm_screen = tms;
            demo_tm_ctx = tms->tasks[mm].ctx;
            demo_tm_mgr = mm;
            lm_task_set_opacity(tms, mm, 0.92f);
            demo_check(lm_cmd_bind("tm_open", demo_tm_open_cb, NULL) == 0 &&
                       lm_cmd_bind("tm_hide", demo_tm_hide_cb, NULL) == 0 &&
                       lm_cmd_bind("tm_refresh", demo_tm_refresh_cb, NULL) == 0 &&
                       lm_cmd_bind("tm_kill", demo_tm_kill_cb, NULL) == 0,
                       "task manager binds 4 scripted commands");
            /* built-in LVGL-style commands operate on the attached context */
            lm_lvgl_target(tms->tasks[mm].ctx);
            demo_check(lm_lvgl_run("text(tm_probe,\"42\");hide(tm_probe);"
                                   "show(tm_probe);hide(tm_probe);") == 4,
                       "lm_lvgl_run executes 4 built-in LVGL commands");
            demo_check(lm__cmd_streq(lm_text(lm_by_id(tms->tasks[mm].ctx, "tm_probe")), "42"),
                       "built-in text command updates the widget");
            demo_check(lm_lvgl_run("lv_label_set_text(tm_probe,\"lvgl\");") == 1 &&
                       lm__cmd_streq(lm_text(lm_by_id(tms->tasks[mm].ctx, "tm_probe")), "lvgl"),
                       "LVGL spelling lv_label_set_text is accepted");
            {
                lm_input ti;
                lm_input_begin(&ti, DEMO_W, DEMO_H);
                for (int f = 0; f < 90; f++) lm_task_frame(tms, &ti, 1.0f / 30.0f);
                demo_check(lm_lvgl_run("tm_open();tm_refresh();") == 2,
                           "lm_lvgl_run runs a multi-command manager script");
                lm_task_frame(tms, &ti, 1.0f / 30.0f);
            }
            {
                lm_node* t0 = lm_by_id(tms->tasks[mm].ctx, "tm_time0");
                const char* txt = (t0 && t0->first) ? t0->first->text : NULL;
                demo_check(txt && txt[0] && txt[1], "overlay shows live running time");
                {
                    lm_node* s0 = lm_by_id(tms->tasks[mm].ctx, "tm_state0");
                    demo_check(s0 && s0->first && lm__cmd_streq(s0->first->text, "RUN"),
                               "overlay shows RUN state");
                }
            }
            {
                /* identical pixel: hidden -> opaque overlay -> translucent overlay */
                lm_input ti;
                lm_input_begin(&ti, DEMO_W, DEMO_H);
                uint32_t under, opaque, mix;
                lm_task_set_visible(tms, mm, 0);
                lm_task_frame(tms, &ti, 1.0f / 60.0f);
                under = tm_out[140 * DEMO_W + 350];
                lm_task_set_opacity(tms, mm, 1.0f);
                lm_task_set_visible(tms, mm, 1);
                lm_task_frame(tms, &ti, 1.0f / 60.0f);
                opaque = tm_out[140 * DEMO_W + 350];
                lm_task_set_opacity(tms, mm, 0.92f);
                lm_task_frame(tms, &ti, 1.0f / 60.0f);
                mix = tm_out[140 * DEMO_W + 350];
                demo_check(mix != under && mix != opaque,
                           "translucent overlay keeps the windows below visible");
                demo_check(lm_task_hit(tms, 350.0f, 140.0f) == mm,
                           "overlay window sits on top for hit-testing");
            }
            lm_host_write_png("demo_26_taskmgr.png", tm_out, DEMO_W, DEMO_H);
            {
                lm_task_info mi[8];
                demo_check(lm_lvgl_run("tm_kill(\"graph\");tm_refresh();") == 2,
                           "lm_lvgl_run kills a namespace by name");
                demo_check(lm_task_get(tms, mi, 8) == 3,
                           "task manager list drops to 3 namespaces");
                demo_check(tms->tasks[mg].ctx == NULL,
                           "killed namespace releases its context");
                {
                    lm_node* cnt = lm_by_id(tms->tasks[mm].ctx, "tm_count");
                    demo_check(cnt && cnt->first &&
                               lm__cmd_streq(cnt->first->text, "3 namespaces"),
                               "overlay count text updates after kill");
                }
                {
                    lm_node* s1 = lm_by_id(tms->tasks[mm].ctx, "tm_state1");
                    demo_check(s1 && s1->first &&
                               lm__cmd_streq(s1->first->text, "CLOSED"),
                               "killed row switches to CLOSED");
                }
            }
            demo_check(lm_lvgl_run("tm_hide();") == 1 && !tms->tasks[mm].visible,
                       "tm_hide hides the manager overlay");
            demo_check(lm_lvgl_run("tm_open();") == 1 && tms->tasks[mm].visible,
                       "tm_open restores the manager overlay");
            lm_cmd_unbind("tm_open");
            lm_cmd_unbind("tm_hide");
            lm_cmd_unbind("tm_refresh");
            lm_cmd_unbind("tm_kill");
            lm_lvgl_target(NULL);
            demo_tm_screen = NULL;
            demo_tm_ctx = NULL;
            demo_tm_mgr = -1;
            lm_task_destroy(tms);
        }
    }

    /* 21. LVGL compatibility layer: build a screen with lv_* calls only. */
#if LM_LVGL_COMPAT
    {
        static uint32_t lv_out[DEMO_W * DEMO_H];
        static const char* lv_css = "body{margin:0;background:#070b14;}";
        static const char* lv_page = "<html><body></body></html>";
        lm_task_screen* lvs = lm_task_create(lv_out, DEMO_W, DEMO_H, DEMO_W);
        demo_check(lvs != NULL, "lvgl demo screen");
        if (lvs) {
            int li = lm_task_add(lvs, "lvgl", lv_page, lv_css,
                                 BG_TASK_FIXED, (lm_rect){ 0, 0, 1200, 800 });
            lm_ctx* lc = (li >= 0) ? lvs->tasks[li].ctx : NULL;
            demo_check(lc != NULL, "lvgl task context");
            lm_lvgl_target(lc);
            lv_init();
            lv_obj_t* scr = lv_scr_act();
            demo_check(scr != NULL, "lv_scr_act creates the root screen");

            lv_obj_t* title = lv_label_create(scr);
            lv_obj_set_pos(title, 48, 28);
            lv_obj_set_style_text_size(title, 26, 0);
            lv_obj_set_style_text_color(title, lv_color_hex(0xf8fafc), 0);
            lv_label_set_text(title, "LVGL compatibility layer");

            lv_obj_t* sub = lv_label_create(scr);
            lv_obj_set_pos(sub, 48, 66);
            lv_obj_set_style_text_size(sub, 10, 0);
            lv_obj_set_style_text_color(sub, lv_color_hex(0x64748b), 0);
            lv_label_set_text(sub, "lv_obj / lv_label / lv_btn / lv_bar / lv_slider / lv_switch / lv_chart");

            /* card 1: CPU / memory */
            lv_obj_t* c1 = lv_obj_create(scr);
            lv_obj_set_pos(c1, 48, 104);
            lv_obj_set_size(c1, 340, 236);
            lv_obj_set_style_bg_color(c1, lv_color_hex(0x111c30), 0);
            lv_obj_set_style_radius(c1, 16, 0);
            lv_obj_set_style_border_width(c1, 1, 0);
            lv_obj_set_style_border_color(c1, lv_color_hex(0x22314c), 0);

            lv_obj_t* k1 = lv_label_create(c1);
            lv_obj_set_pos(k1, 24, 18);
            lv_obj_set_style_text_color(k1, lv_color_hex(0x7dd3fc), 0);
            lv_label_set_text(k1, "CPU LOAD");

            lv_obj_t* v1 = lv_label_create(c1);
            lv_obj_set_pos(v1, 24, 38);
            lv_obj_set_style_text_size(v1, 38, 0);
            lv_obj_set_style_text_color(v1, lv_color_hex(0xfbbf24), 0);
            lv_label_set_text(v1, "42%");

            lv_obj_t* b1 = lv_bar_create(c1);
            lv_obj_set_pos(b1, 24, 96);
            lv_obj_set_size(b1, 292, 12);
            lv_bar_set_value(b1, 42, 0);
            lm_set_attr(lc, lv_obj_node(b1), "id", "lv_bar1");

            lv_obj_t* k2 = lv_label_create(c1);
            lv_obj_set_pos(k2, 24, 118);
            lv_obj_set_style_text_color(k2, lv_color_hex(0x94a3b8), 0);
            lv_label_set_text(k2, "MEMORY  68%");

            lv_obj_t* b2 = lv_bar_create(c1);
            lv_obj_set_pos(b2, 24, 138);
            lv_obj_set_size(b2, 292, 10);
            lv_bar_set_value(b2, 68, 0);

            lv_obj_t* k3 = lv_label_create(c1);
            lv_obj_set_pos(k3, 24, 162);
            lv_obj_set_style_text_color(k3, lv_color_hex(0x64748b), 0);
            lv_label_set_text(k3, "uptime 2h 14m");

            /* card 2: throughput chart */
            lv_obj_t* c2 = lv_obj_create(scr);
            lv_obj_set_pos(c2, 412, 104);
            lv_obj_set_size(c2, 340, 236);
            lv_obj_set_style_bg_color(c2, lv_color_hex(0x111c30), 0);
            lv_obj_set_style_radius(c2, 16, 0);
            lv_obj_set_style_border_width(c2, 1, 0);
            lv_obj_set_style_border_color(c2, lv_color_hex(0x22314c), 0);

            lv_obj_t* k4 = lv_label_create(c2);
            lv_obj_set_pos(k4, 24, 18);
            lv_obj_set_style_text_color(k4, lv_color_hex(0x7dd3fc), 0);
            lv_label_set_text(k4, "THROUGHPUT");

            lv_obj_t* v2 = lv_label_create(c2);
            lv_obj_set_pos(v2, 24, 38);
            lv_obj_set_style_text_size(v2, 22, 0);
            lv_obj_set_style_text_color(v2, lv_color_hex(0x34d399), 0);
            lv_label_set_text(v2, "1.92 Gbps");

            lv_obj_t* ch1 = lv_chart_create(c2);
            lv_obj_set_pos(ch1, 24, 82);
            lv_obj_set_size(ch1, 292, 134);
            lv_chart_set_type(ch1, LV_CHART_TYPE_AREA);
            lm_set_attr(lc, lv_obj_node(ch1), "id", "lv_chart1");
            for (int i = 0; i < 12; i++)
                lv_chart_set_next_value(ch1, 0, 20 + (i * 7) % 34);

            /* card 3: controls */
            lv_obj_t* c3 = lv_obj_create(scr);
            lv_obj_set_pos(c3, 776, 104);
            lv_obj_set_size(c3, 376, 236);
            lv_obj_set_style_bg_color(c3, lv_color_hex(0x111c30), 0);
            lv_obj_set_style_radius(c3, 16, 0);
            lv_obj_set_style_border_width(c3, 1, 0);
            lv_obj_set_style_border_color(c3, lv_color_hex(0x22314c), 0);

            lv_obj_t* k5 = lv_label_create(c3);
            lv_obj_set_pos(k5, 24, 18);
            lv_obj_set_style_text_color(k5, lv_color_hex(0x7dd3fc), 0);
            lv_label_set_text(k5, "CONTROLS");

            lv_obj_t* btn = lv_btn_create(c3);
            lv_obj_set_pos(btn, 24, 46);
            lv_obj_set_size(btn, 150, 40);
            lm_set_attr(lc, lv_obj_node(btn), "id", "lv_btn");
            {
                lv_obj_t* bl = lv_label_create(btn);
                lv_label_set_text(bl, "Apply");
                lv_obj_set_pos(bl, 54, 12);
                lv_obj_set_style_text_color(bl, lv_color_hex(0xffffff), 0);
            }

            lv_obj_t* sw = lv_switch_create(c3);
            lv_obj_set_pos(sw, 200, 54);
            lm_set_attr(lc, lv_obj_node(sw), "id", "lv_sw");
            lv_obj_add_state(sw, LV_STATE_CHECKED);

            lv_obj_t* sl = lv_slider_create(c3);
            lv_obj_set_pos(sl, 24, 104);
            lv_obj_set_size(sl, 320, 20);
            lv_slider_set_range(sl, 0, 100);
            lv_slider_set_value(sl, 64, 0);
            lm_set_attr(lc, lv_obj_node(sl), "id", "lv_sl");

            lv_obj_t* k6 = lv_label_create(c3);
            lv_obj_set_pos(k6, 24, 134);
            lv_obj_set_style_text_color(k6, lv_color_hex(0x94a3b8), 0);
            lv_label_set_text(k6, "volume 64%");

            lv_obj_t* st = lv_label_create(c3);
            lv_obj_set_pos(st, 24, 164);
            lv_obj_set_style_text_color(st, lv_color_hex(0x64748b), 0);
            lv_label_set_text(st, "button clicks: 0");
            lm_set_attr(lc, lv_obj_node(st), "id", "lv_status");

            /* bottom: bar chart */
            lv_obj_t* c4 = lv_obj_create(scr);
            lv_obj_set_pos(c4, 48, 360);
            lv_obj_set_size(c4, 1104, 380);
            lv_obj_set_style_bg_color(c4, lv_color_hex(0x0d1627), 0);
            lv_obj_set_style_radius(c4, 16, 0);
            lv_obj_set_style_border_width(c4, 1, 0);
            lv_obj_set_style_border_color(c4, lv_color_hex(0x1b2b45), 0);

            lv_obj_t* k7 = lv_label_create(c4);
            lv_obj_set_pos(k7, 24, 20);
            lv_obj_set_style_text_color(k7, lv_color_hex(0x7dd3fc), 0);
            lv_label_set_text(k7, "SENSOR HISTORY");

            lv_obj_t* ch2 = lv_chart_create(c4);
            lv_obj_set_pos(ch2, 24, 50);
            lv_obj_set_size(ch2, 1056, 300);
            lv_chart_set_type(ch2, LV_CHART_TYPE_BAR);
            lm_set_attr(lc, lv_obj_node(ch2), "id", "lv_chart2");
            for (int i = 0; i < 12; i++)
                lv_chart_set_next_value(ch2, 0, 24 + (i * 11) % 58);

            lv_obj_t* foot = lv_label_create(scr);
            lv_obj_set_pos(foot, 48, 756);
            lv_obj_set_style_text_color(foot, lv_color_hex(0x475569), 0);
            lv_label_set_text(foot, "built with lv_init / lv_obj_create / lv_label_set_text - no external LVGL");

            lv_obj_add_event_cb(btn, demo_lv_on_click, LV_EVENT_CLICKED, NULL);
            demo_check(lv_obj_get_child_cnt(scr) >= 5, "lvgl objects attached to screen");
            demo_check(lv_obj_get_child_cnt(c1) == 6, "lvgl children tracked per object");

            {
                lm_input li2;
                lm_input_begin(&li2, DEMO_W, DEMO_H);
                for (int f = 0; f < 2; f++) lm_task_frame(lvs, &li2, 1.0f / 60.0f);
            }
            demo_lv_clicks = 0;
            lm_emit(lc, lv_obj_node(btn), "__lvgl_click");
            demo_check(demo_lv_clicks == 1, "lv_obj_add_event_cb fires on click");
            {
                lm_node* sn = lm_by_id(lc, "lv_status");
                demo_check(sn && sn->first && lm__cmd_streq(sn->first->text, "button clicks: 1"),
                           "event handler updates a label");
            }
            demo_check(lm_lvgl_run("barval(lv_bar1,88);sliderval(lv_sl,30);"
                                   "checked(lv_sw,0);chartadd(lv_chart2,96);") == 4,
                       "lm_lvgl_run drives LVGL widgets by id");
            demo_check((int)lm_node_value(lv_obj_node(lm_lvgl_obj(lc, "lv_bar1"))) == 88,
                       "barval command sets the bar value");
            demo_check(lv_slider_get_value(lm_lvgl_obj(lc, "lv_sl")) == 30,
                       "sliderval command sets the slider value");
            demo_check(!lm_is_checked(lv_obj_node(lm_lvgl_obj(lc, "lv_sw"))),
                       "checked command clears the switch");
            demo_check(lm_lvgl_run("hide(lv_chart1);show(lv_chart1);") == 2,
                       "hide/show work on LVGL objects");

            /* ---- broad API surface smoke tests (hidden container) -------- */
            {
                lv_obj_t* tc = lv_obj_create(scr);
                lv_obj_add_flag(tc, LV_OBJ_FLAG_HIDDEN);

                lv_obj_t* cb = lv_checkbox_create(tc);
                lv_checkbox_set_text(cb, "Enable TTF");
                demo_check(lm_streq_(lv_checkbox_get_text(cb), "Enable TTF"),
                           "lv_checkbox_create / set_text");

                lv_obj_t* ta = lv_textarea_create(tc);
                lv_textarea_set_text(ta, "abc");
                lv_textarea_add_text(ta, "def");
                demo_check(lm_streq_(lv_textarea_get_text(ta), "abcdef"),
                           "lv_textarea add_text");
                lv_textarea_set_one_line(ta, 1);
                demo_check(ta->has_h && ta->h == 34, "lv_textarea one-line height");

                lv_obj_t* dd = lv_dropdown_create(tc);
                lv_dropdown_set_options(dd, "Auto\nFast\nSlow");
                lv_dropdown_set_selected(dd, 2);
                demo_check(lv_dropdown_get_selected(dd) == 2,
                           "lv_dropdown options / selected");

                lv_obj_t* arc = lv_arc_create(tc);
                lv_arc_set_value(arc, 72);
                demo_check(lv_arc_get_value(arc) == 72, "lv_arc value");

                lv_obj_t* spn = lv_spinner_create(tc, 1000, 60);
                demo_check(spn != NULL, "lv_spinner_create");

                lv_obj_t* led = lv_led_create(tc);
                lv_led_on(led);
                lv_led_toggle(led);
                demo_check(led != NULL, "lv_led create / on / toggle");

                lv_obj_t* ln = lv_line_create(tc);
                lv_point_t pts[4] = { {0, 10}, {20, 4}, {40, 18}, {60, 8} };
                lv_line_set_points(ln, pts, 4);
                demo_check(ln != NULL, "lv_line_set_points");

                lv_obj_t* lst = lv_list_create(tc);
                demo_check(lv_list_add_text(lst, "Header") != NULL &&
                           lv_list_add_btn(lst, NULL, "Item") != NULL,
                           "lv_list add text / button");

                lv_obj_t* ta2 = lv_textarea_create(tc);
                lv_obj_t* kb = lv_keyboard_create(tc);
                lv_keyboard_set_textarea(kb, ta2);
                {
                    lm_node* keyn = (kb && kb->node && kb->node->first) ? kb->node->first->first : NULL;
                    demo_check(keyn != NULL, "lv_keyboard builds key rows");
                    if (keyn) {
                        lm_emit(lc, keyn, "__lvgl_key");
                        demo_check(lm_streq_(lv_textarea_get_text(ta2), "1"),
                                   "keyboard click types into textarea");
                    }
                    lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_NUMBER);
                    {
                        int nk = 0;
                        for (lm_node* k = (kb->node && kb->node->first) ?
                             kb->node->first->first : NULL; k; k = k->next) nk++;
                        demo_check(nk == 3, "lv_keyboard_set_mode number layout");
                    }
                }
                {
                    lv_obj_t* ch = lv_chart_create(tc);
                    lv_chart_set_point_count(ch, 4);
                    for (int i = 0; i < 6; i++) lv_chart_set_next_value(ch, 0, i * 10);
                    demo_check(ch->chart_n == 4 && ch->chart[3] == 50,
                               "lv_chart point_count windows the series");
                    lv_chart_set_range(ch, 0, 0, 80);
                    demo_check(ch->minv == 0 && ch->maxv == 80,
                               "lv_chart range sets min/max");
                }

                lv_obj_t* ea = lv_obj_create(tc);
                lv_obj_t* eb = lv_obj_create(tc);
                demo_check(lv_obj_get_index(eb) == 0, "lv_obj_get_index");
                lv_obj_move_to_index(eb, 3);
                demo_check(lv_obj_get_index(eb) == 3, "lv_obj_move_to_index");

                demo_lv_clicks = 0;
                lv_obj_add_event_cb(ea, demo_lv_on_click, LV_EVENT_CLICKED, NULL);
                lv_event_send(ea, LV_EVENT_CLICKED, NULL);
                demo_check(demo_lv_clicks == 1, "lv_event_send dispatches");
                lv_obj_remove_event_cb(ea, demo_lv_on_click);
                lv_event_send(ea, LV_EVENT_CLICKED, NULL);
                demo_check(demo_lv_clicks == 1, "lv_obj_remove_event_cb detaches");

                {
                    lv_obj_t* tbl = lv_table_create(tc);
                    lv_table_set_row_cnt(tbl, 2);
                    lv_table_set_col_cnt(tbl, 2);
                    lv_table_set_cell_value(tbl, 0, 0, "A");
                    lv_table_set_cell_value(tbl, 1, 1, "B");
                    lv_table_set_col_width(tbl, 0, 80);
                    demo_check(lm_streq_(lv_table_get_cell_value(tbl, 0, 0), "A") &&
                               lm_streq_(lv_table_get_cell_value(tbl, 1, 1), "B"),
                               "lv_table grid cells / row / column");
                }
                {
                    lv_obj_t* bm = lv_btnmatrix_create(tc);
                    static const char* bmap[] = { "OK", "Cancel", "", "Yes", "No", NULL };
                    lv_btnmatrix_set_map(bm, bmap);
                    demo_check(lm_streq_(lv_btnmatrix_get_btn_text(bm, 0), "OK") &&
                               lm_streq_(lv_btnmatrix_get_btn_text(bm, 2), "Yes"),
                               "lv_btnmatrix map rows / columns");
                    lm_node* b0 = (bm->node && bm->node->first) ? bm->node->first->first : NULL;
                    demo_check(b0 != NULL, "lv_btnmatrix builds buttons");
                    if (b0) {
                        lm_emit(lc, b0, "__lvgl_btnm");
                        demo_check(lv_btnmatrix_get_selected_btn(bm) == 0,
                                   "lv_btnmatrix click selects a button");
                    }
                }
                {
                    lv_obj_t* mt = lv_meter_create(tc);
                    lv_meter_set_scale_range(mt, NULL, 0, 200, 240, 0);
                    void* sc = lv_meter_add_scale(mt);
                    lv_meter_set_indicator_value(mt, sc, 120);
                    demo_check((int)lm_node_value(mt->node) == 120,
                               "lv_meter scale / needle value");
                }
                {
                    lv_obj_t* im = lv_img_create(tc);
                    static const uint32_t dot[4] = {
                        0xff0000ffu, 0x00ff00ffu, 0x0000ffffu, 0xffffffffu
                    };
                    lv_img_dsc_t dsc = { 2, 2, dot };
                    lv_img_set_src(im, &dsc);
                    demo_check(im->node->img_px == dot && im->node->img_w == 2,
                               "lv_img_set_src binds raster data");
                }
                {
                    lm_qoi_desc qi;
                    static uint32_t qpx[16 * 16];
                    demo_check(lm_qoi_info(demo_qoi_logo, sizeof demo_qoi_logo, &qi) &&
                               qi.width == 16 && qi.height == 16 && qi.channels == 4,
                               "lm_qoi_info reads the header");
                    demo_check(lm_qoi_decode(demo_qoi_logo, sizeof demo_qoi_logo,
                                             qpx, 16 * 16, &qi) &&
                               qpx[255] == DEMO_QOI_LAST,
                               "lm_qoi_decode covers RUN/DIFF/LUMA/INDEX/RGB");
                    demo_check(!lm_qoi_decode(demo_qoi_logo, sizeof demo_qoi_logo,
                                              qpx, 10, &qi),
                               "lm_qoi_decode rejects a small output buffer");
                    lv_obj_t* qim = lv_img_create(tc);
                    demo_check(lv_img_set_qoi(qim, demo_qoi_logo,
                                              sizeof demo_qoi_logo) &&
                               qim->node->img_w == 16,
                               "lv_img_set_qoi binds a decoded image");
                }
                {
                    lv_style_t stl;
                    lv_style_init(&stl);
                    lv_style_set_bg_color(&stl, lv_color_hex(0x123456));
                    lv_style_set_radius(&stl, 9);
                    lv_obj_add_style(ea, &stl, 0);
                    demo_check(ea->has_bg && ea->bg_rgb == 0x123456u && ea->radius == 9,
                               "lv_style applies to an object");
                }
                {
                    lv_group_t* grp = lv_group_create();
                    lv_group_add_obj(grp, ea);
                    lv_group_add_obj(grp, eb);
                    lv_group_focus_obj(eb);
                    demo_check(lv_group_get_focused(grp) == eb &&
                               lv_obj_get_focused_obj() == eb,
                               "lv_group focus tracking");
                    lv_group_remove_obj(eb);
                    demo_check(lv_group_get_focused(grp) == ea,
                               "lv_group remove advances focus");
                    lv_group_del(grp);
                }

                demo_lv_timer_ticks = 0;
                lv_timer_t* tm = lv_timer_create(demo_lv_timer_cb, 10, NULL);
                lv_tick_inc(20);
                lv_timer_handler();
                demo_check(tm != NULL && demo_lv_timer_ticks == 1,
                           "lv_timer_create / handler fires");
                lv_timer_del(tm);

                demo_lv_anim_val = 0;
                lv_anim_t an;
                lv_anim_init(&an);
                lv_anim_set_var(&an, &demo_lv_anim_val);
                lv_anim_set_exec_cb(&an, demo_lv_anim_exec);
                lv_anim_set_values(&an, 0, 100);
                lv_anim_set_time(&an, 200);
                demo_check(lv_anim_start(&an) != NULL && demo_lv_anim_val == 0,
                           "lv_anim_start registers an animation");
                lv_tick_inc(200);
                lv_timer_handler();
                demo_check(demo_lv_anim_val == 100,
                           "lv_anim interpolates to the end value over time");

                demo_check(lv_disp_get_default() != NULL &&
                           lv_disp_get_hor_res(NULL) > 0,
                           "display driver stubs report a resolution");

                lv_obj_del(tc);
            }

            {
                lm_input li3;
                lm_input_begin(&li3, DEMO_W, DEMO_H);
                lm_task_frame(lvs, &li3, 1.0f / 60.0f);
            }
            lm_host_write_png("demo_27_lvgl.png", lv_out, DEMO_W, DEMO_H);
            lv_deinit();
            lm_lvgl_target(NULL);
            lm_task_destroy(lvs);
        }
    }
#endif /* LM_LVGL_COMPAT */

    /* 22. LandmanlesOS: a complete desktop built from all features - isolated
     *     window namespaces, vector icons, gauges, every chart type, forms,
     *     tables, TTF text, wallpaper, CRT post-processing and fault recovery. */
    {
        static uint32_t sys_out[DEMO_W * DEMO_H];
        static const char* sys_css =
            "body{margin:0;background:#0b1220;color:#e6edf7;font-size:12px;}\n"
            ".win{height:100%;display:flex;flex-direction:column;background:#0d1626;}\n"
            ".bar{display:flex;justify-content:space-between;align-items:center;"
            "padding:9px 12px;color:#fff;font-weight:700;font-size:12px;}\n"
            ".body{flex:1;padding:10px;display:flex;flex-direction:column;gap:8px;overflow:auto;}\n"
            ".row{display:flex;align-items:center;justify-content:space-between;gap:8px;}\n"
            ".grid{display:grid;grid-template-columns:1fr 1fr;gap:8px;}\n"
            ".card{background:#111c30;border:1px solid #22314d;border-radius:10px;"
            "padding:8px 10px;display:flex;flex-direction:column;gap:6px;}\n"
            ".k{color:#94a3b8;font-size:10px;letter-spacing:0.4px;}\n"
            ".big{font-size:20px;font-weight:700;color:#f8fafc;}\n"
            ".pill{font-size:9px;padding:2px 7px;border-radius:8px;"
            "background:#0e3a2a;color:#6ee7b7;}\n"
            ".pill.warn{background:#3a2a0e;color:#fbbf24;}\n"
            "button{background:#2563eb;color:#fff;border:0;border-radius:7px;"
            "padding:6px 10px;font-size:11px;}\n"
            "button.ghost{background:#1e293b;}\n"
            "input[type=range]{width:100%;}\n"
            "gauge{width:100%;height:112px;}\n"
            "chart{width:100%;height:104px;}\n"
            "table{width:100%;border-collapse:collapse;font-size:10px;}\n"
            "th{color:#64748b;text-align:left;padding:3px 5px;}\n"
            "td{padding:3px 5px;border-bottom:1px solid #1e293b;}\n"
            "textarea{width:100%;height:62px;background:#0b1220;color:#e2e8f0;"
            "border:1px solid #22314d;border-radius:8px;padding:6px;font-size:11px;}\n"
            "select{width:100%;background:#0b1220;color:#e2e8f0;"
            "border:1px solid #22314d;border-radius:7px;padding:5px;font-size:11px;}\n"
            ".keys{display:grid;grid-template-columns:1fr 1fr 1fr 1fr;gap:5px;}\n"
            ".skeleton{width:100%;height:12px;}\n"
            "li{margin-bottom:3px;color:#cbd5e1;}\n";
        static const char* sys_mon_html =
            "<html><body><div class='win'>"
            "<div class='bar' style='background:#0f766e'><b>System Monitor</b>"
            "<span class='pill'>LIVE</span></div><div class='body'>"
            "<div class='grid'>"
            "<div class='card'><div class='row'><span class='k'>CPU</span>"
            "<icon name='cpu' color='#22d3ee'></icon></div><gauge value='62'></gauge></div>"
            "<div class='card'><div class='row'><span class='k'>MEMORY</span>"
            "<icon name='server' color='#818cf8'></icon></div><gauge value='48'></gauge></div>"
            "</div>"
            "<div class='card'><div class='row'><span class='k'>NETWORK THROUGHPUT</span>"
            "<span class='pill'>2.4 GB/s</span></div>"
            "<chart type='area' data='12,18,15,24,20,31,26,38,34,44,40,52' "
            "color='#22d3ee'></chart></div>"
            "<div class='card'><div class='row'><span class='k'>TASKS / SEC</span>"
            "<span class='big'>1,284</span></div>"
            "<chart type='sparkline' data='30,34,28,40,36,48,42,55,50,62' "
            "color='#34d399'></chart></div>"
            "<div class='row'><span class='k'>kernel</span><span class='pill'>healthy</span></div>"
            "</div></div></body></html>";
        static const char* sys_ctl_html =
            "<html><body><div class='win'>"
            "<div class='bar' style='background:#6d28d9'><b>Control Center</b>"
            "<icon name='settings' color='#ffffff'></icon></div><div class='body'>"
            "<div class='card'><div class='row'><span class='k'>DISPLAY BRIGHTNESS</span>"
            "<span class='pill'>auto</span></div>"
            "<input type='range' id='sys_bright' min='0' max='100' value='72'></div>"
            "<div class='row'><span>Wi-Fi</span><switch checked></switch></div>"
            "<div class='row'><span>Bluetooth</span><switch></switch></div>"
            "<div class='row'><span>Notifications</span><input type='checkbox' checked></div>"
            "<div class='card'><span class='k'>POWER PROFILE</span>"
            "<select><option>Balanced</option><option>Performance</option>"
            "<option>Eco</option></select></div>"
            "<div class='card'><div class='row'><span class='k'>STORAGE</span>"
            "<span class='pill warn'>68%</span></div><progress value='68'></progress></div>"
            "<div class='card'><span class='k'>SERVICES</span>"
            "<table><tr><th>node</th><th>state</th><th>load</th></tr>"
            "<tr><td>gfx</td><td>run</td><td>62%</td></tr>"
            "<tr><td>net</td><td>run</td><td>31%</td></tr>"
            "<tr><td>ttf</td><td>idle</td><td>4%</td></tr></table></div>"
            "<div class='row'><rating value='4' max='5'></rating>"
            "<button>Apply</button></div>"
            "</div></div></body></html>";
        static const char* sys_notes_html =
            "<html><body><div class='win'>"
            "<div class='bar' style='background:#b45309'><b>Notes &amp; Shell</b>"
            "<icon name='code' color='#ffffff'></icon></div><div class='body'>"
            "<div class='card'><span class='k'>TERMINAL</span>"
            "<textarea placeholder='type a command...'>ls /dev</textarea></div>"
            "<div class='keys'>"
            "<button class='ghost'>1</button><button class='ghost'>2</button>"
            "<button class='ghost'>3</button><button class='ghost'>del</button>"
            "<button class='ghost'>4</button><button class='ghost'>5</button>"
            "<button class='ghost'>6</button><button class='ghost'>run</button>"
            "</div>"
            "<ul><li>mount /dev/sd0</li><li>start gui --safe</li>"
            "<li>log: all namespaces healthy</li></ul>"
            "<details><summary>session info</summary>"
            "<div class='k'>4 namespaces, 1200x800, CRT 24</div></details>"
            "<div class='row'><tag>bare-metal</tag><tag>c99</tag>"
            "<kbd>Ctrl</kbd><kbd>G</kbd></div>"
            "</div></div></body></html>";
        static const char* sys_media_html =
            "<html><body><div class='win'>"
            "<div class='bar' style='background:#be185d'><b>Media Lab</b>"
            "<icon name='layers' color='#ffffff'></icon></div><div class='body'>"
            "<ttf font='ui' size='20'>LandmanlesOS</ttf>"
            "<div class='card'><span class='k'>RADAR</span>"
            "<chart type='radar' data='82,64,74,58,88' "
            "labels='CPU,NET,GFX,IO,MEM'></chart></div>"
            "<div class='grid'>"
            "<div class='card'><span class='k'>HEATMAP</span>"
            "<chart type='heatmap' cols='6' "
            "data='2,4,6,9,14,11,3,6,8,12,18,15'></chart></div>"
            "<div class='card'><span class='k'>LOAD</span>"
            "<chart type='hbar' data='92,78,64,51' labels='c0,c1,c2,c3'></chart></div>"
            "</div>"
            "<div class='row'><spinner></spinner><avatar>LM</avatar>"
            "<rating value='5' max='5'></rating><button class='ghost'>Open</button></div>"
            "<div class='row'><skeleton></skeleton><badge>new</badge></div>"
            "</div></div></body></html>";
        lm_rect sys_frames[4] = {
            { 16.0f, 16.0f, 568.0f, 368.0f },
            { 600.0f, 16.0f, 584.0f, 368.0f },
            { 16.0f, 392.0f, 568.0f, 360.0f },
            { 600.0f, 392.0f, 584.0f, 360.0f }
        };
        lm_window_manager* swm = lm_wm_create(sys_out, DEMO_W, DEMO_H, DEMO_W);
        demo_check(swm != NULL, "system: desktop compositor created");
        if (swm) {
            lm_wm_set_background_image(swm, demo_wall_px, 480, 300);
            lm_wm_set_bounce(swm, 1);
            lm_wm_set_crt(swm, 24);
            lm_wm_set_taskbar(swm, 1);
            demo_check(lm_wm_taskbar_height(swm) == LM_WM_TASKBAR_H,
                       "system: taskbar enabled");
            int w0 = lm_wm_add(swm, "Monitor", sys_frames[0], sys_mon_html, sys_css, NULL, 0, 0, 0);
            int w1 = lm_wm_add(swm, "Control", sys_frames[1], sys_ctl_html, sys_css, NULL, 0, 0, 0);
            int w2 = lm_wm_add(swm, "Notes", sys_frames[2], sys_notes_html, sys_css, NULL, 0, 0, 0);
            int w3 = lm_wm_add(swm, "Media", sys_frames[3], sys_media_html, sys_css, NULL, 0, 0, 0);
            demo_check(w0 >= 0 && w1 >= 0 && w2 >= 0 && w3 >= 0,
                       "system: four app windows added");
            demo_check(lm_wm_healthy(swm) == 4, "system: all namespaces healthy");
            if (demo_font_len && w3 >= 0 && swm->wins[w3].ctx)
                lm_load_ttf(swm->wins[w3].ctx, "ui", demo_font_buf, demo_font_len);

            {
                lm_input si;
                lm_input_begin(&si, DEMO_W, DEMO_H);
                for (int f = 0; f < 4; f++) lm_wm_frame(swm, &si, 1.0f / 60.0f);
            }
            /* each window must actually change the framebuffer where it sits */
            {
                static const int sx[4] = { 300, 900, 300, 900 };
                static const int sy[4] = { 200, 200, 600, 600 };
                int painted = 0;
                lm_input bi;
                lm_input_begin(&bi, DEMO_W, DEMO_H);
                for (int i = 0; i < 4; i++) {
                    uint32_t hidden_px, shown_px;
                    lm_wm_set_visible(swm, i, 0);
                    for (int f = 0; f < 2; f++) lm_wm_frame(swm, &bi, 1.0f / 60.0f);
                    hidden_px = sys_out[sy[i] * DEMO_W + sx[i]];
                    lm_wm_set_visible(swm, i, 1);
                    for (int f = 0; f < 2; f++) lm_wm_frame(swm, &bi, 1.0f / 60.0f);
                    shown_px = sys_out[sy[i] * DEMO_W + sx[i]];
                    if (hidden_px != shown_px) painted++;
                }
                demo_check(painted == 4, "system: every app window paints its content");
            }
            demo_check(lm_wm_hit(swm, 300.0f, 200.0f) == w0,
                       "system: hit-testing selects the top window");
            lm_wm_resize(swm, w0, 520, 320);
            demo_check((int)swm->wins[w0].frame.w == 520 &&
                       (int)swm->wins[w0].frame.h == 320,
                       "lm_wm_resize reflows a window");
            lm_wm_resize(swm, w0, 568, 368);
            lm_wm_minimize(swm, w2);
            demo_check(lm_wm_is_minimized(swm, w2),
                       "lm_wm_minimize hides a window");
            lm_wm_restore(swm, w2);
            demo_check(!lm_wm_is_minimized(swm, w2),
                       "lm_wm_restore brings it back");
            {
                lm_input ci;
                lm_input_begin(&ci, DEMO_W, DEMO_H);
                ci.mouse_x = 64.0f + (float)w1 * 110.0f + 50.0f;
                ci.mouse_y = (float)(DEMO_H - 18);
                ci.mouse_down = 1;
                ci.mouse_pressed = 1;
                lm_wm_frame(swm, &ci, 1.0f / 60.0f);
                demo_check(lm_wm_focused(swm) == w1,
                           "system: taskbar button focuses its window");
            }
            lm_host_write_png("demo_28_system.png", sys_out, DEMO_W, DEMO_H);

            lm_wm_fault(swm, w3);
            demo_check(lm_wm_healthy(swm) == 3,
                       "system: one crashed app is quarantined");
            demo_check(lm_wm_restart(swm, w3) == 1 && lm_wm_healthy(swm) == 4,
                       "system: crashed app restarts in place");
            lm_wm_destroy(swm);
        }
    }

    /* restore final state for the self-test: dark theme, overview page, sun icon */
    demo_click(demo_ctx, lm_by_id(demo_ctx, "btn_theme"));
    demo_idle(demo_ctx, 1);
    demo_click(demo_ctx, lm_by_id(demo_ctx, "n1"));
    demo_idle(demo_ctx, 2);

    demo_self_test(demo_ctx);

    printf("demo done. open the PNG files to inspect the UI.\n");
    printf("glyph cache: %d hits / %d misses (%d slots)\n",
           lm_ttf_glyph_cache_hits(), lm_ttf_glyph_cache_misses(),
           LM_GLYPH_CACHE_SLOTS);
    lm_destroy(demo_ctx);
    return demo_failures > 0 ? 3 : 0;
}

#endif /* LM_DEMO_MAIN */
