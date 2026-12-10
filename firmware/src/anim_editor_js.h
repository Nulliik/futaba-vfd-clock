// Web UI widgets with a 5x7 dot-matrix preview: VfdAnim (frame animations),
// VfdFx (brightness effects) and VfdWx (weather display).
// Registered with settings.setCustom(); used via b.Custom("VfdAnim", ...).
// Font data: Adafruit GFX glcdfont (BSD license, (c) Adafruit Industries).
// Note: the Settings web app rewrites some identifiers inside custom JS, so the
// code avoids the substrings EL, popup, Component and the like.
#pragma once
#include <Arduino.h>

static const char ANIM_EDITOR_JS[] PROGMEM = R"js(
class VfdAnim extends WidgetBase {
    // Shared by all widgets: the display's own character ROM (decoded from the
    // 8-MD-06INKM manual, table 2.9), text -> ROM codes and a dot-matrix painter.
    static rom = (() => {
        const h = '00000000000000000000000000000000000000000000000000000000000000000000000000000000303c3f3c30061e7e1e06081c3e7f00007f3e1c0808142a142244285428107f7f007f7f007c7c7c0000000000007f000000007f7f0000007f7f7f00007f7f7f7f007f7f7f7f7f7e7e7e7e7e7c7c7c7c7c78787878787070707070606060606040404040400000000000552a552a552a552a552a30787c7830000000000000004f00000007000700147f147f14242a7f2a12231308646236495522500000070000001c2241000041221c002a1c081c2a08083e080840300000000808080808000030000020100804023e5149453e00427f400042615149462141454b311814127f1027454545393c4a49493001017109073649494936064949291e000036000000403600000814224100141414141400412214080201510906324979413e7c1211127c7f494949363e414141227f4141221c7f494949417f090909013e4149493a7f0808087f00417f41002040413f017f081422417f404040407f020c027f7f0204087f3e4141413e7f090909063e4151215e7f09192946464949493101017f01013f4040403f1f2040201f3f4038403f631408146307087008076151494543007f41410002040810200041417f00040201020440404040400001020400102a2a2a3c3f242424181c22222222182424243f1c2a2a2a2c083e0909020c5252523e3f0404043800243d20002040443d003f0808142200213f20003e021e023c3e0402023c1c2222221c7e1212120c0c1212127e3e04020204242a2a2a12041f2424141e2020203e0e1020100e1e2018201e2214081422064830080622322a262208364141000000770000004141360802010302017f7f7f7f7f1e214121121c2120213c1c2a2a2b2d102b2b2b3c112a2a2a3d112b2a2a3c102a2b2a3c1c224222221c2b2b2b2c1d2a2a2a2d1d2b2a2a2c00253c210000253d210001253c20007914121479702a252a707e4a4a4b43322a1c2a2c7e117f49491825252518182524251819252424181c2121213c1d2120203c04493009043d4242423d3e4140413e1c227f2222487e49494017187018173f053d4a4804443e0505102a2a2b3d00243c210118242425191c2020213d3d050505397d0911217d495555555e4e5151514e30484540201c04040404040404041c0f004864580f2030287400007d000008142a552222552a14087844241867407e25251a223c020204605048447e3e49494922010e01017e3e4949493e62140810607f07080807413f017f417e05090906384645251901192543010c127f120c5e6101615e41635549634a555555297f7f4949497f7f19294600403e01004529112945040404001f0012191512001115150a0009060609207f01010144445f444404027f020410207f201000000000000000000000000000000079151214787f4b4a4a423f4140403e7f4a4a4a4301427e420178151315787e4b4b4b4200437f43003c4343433c3c4141413c7f494949307f01010103603f213f6063147f146322494949367f3008067f7c61110d7c20403e017f7f0101017f474848483f3e227f223e3f20203f600f0808087f7f407f407f3f203f207f017f4848787f4878007f41494949367f087f417f4f2919097f000000000007050700005058545251515254585014161c341440407f404008140814080c100804182a2a2a2a2a1c2a3e2a1c1c2a2a2a1c081c2a080808082a1c087f1c2a080808082a1c7f007f007f0000000000000000000000';
        const cyr = [0x41, 0xDA, 0x42, 0xDB, 0xDC, 0x45, 0xDD, 0xDE, 0xDF, 0xE0, 0x4B, 0xE1, 0x4D, 0x48, 0x4F, 0xE2,
            0x50, 0x43, 0x54, 0xE3, 0xE4, 0x58, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0x00, 0xEB, 0xEC, 0xED];
        const sp = { '°': 0xEF, 'Ä': 0x8E, 'ä': 0x84, 'Ö': 0x99, 'ö': 0x94, 'Ü': 0x9A, 'ü': 0x81, 'Ё': 0x45, 'ё': 0x45 };
        window.vfdUser = window.vfdUser || [];
        window.vfdUser[0] = [0x7F, 0x48, 0x48, 0x48, 0x30];   // Ь lives in CGRAM code 0
        window.vfdCode = ch => {
            const c = ch.charCodeAt(0);
            if (c >= 32 && c < 127) return c;
            if (c < 8 && c > 0) return c;
            if (c >= 0x2460 && c <= 0x2466) return c - 0x2460 + 1;   // ①..⑦: user characters
            if (sp[ch] !== undefined) return sp[ch];
            if (c >= 0x410 && c <= 0x42F) return cyr[c - 0x410];
            if (c >= 0x430 && c <= 0x44F) return cyr[c - 0x430];
            return 63;
        };
        window.vfdGlyph = code => {
            if (code < 8) return window.vfdUser[code] || [0, 0, 0, 0, 0];
            const g = [];
            for (let k = 0; k < 5; k++) g.push(parseInt(h.substr(code * 10 + k * 2, 2), 16));
            return g;
        };
        // codes: array of DIGITS ROM codes, lvl: display brightness 0..255
        window.vfdDraw = (cv, codes, lvl) => {
            const w = Math.max(240, cv.parentElement ? cv.parentElement.clientWidth - 24 : 320);
            const cell = w / 8, dot = Math.min(cell / 6.5, 9), hh = Math.round(dot * 9.5);
            const dpr = window.devicePixelRatio || 1;
            if (cv.width !== Math.round(w * dpr) || cv.height !== Math.round(hh * dpr)) {
                cv.width = Math.round(w * dpr); cv.height = Math.round(hh * dpr);
                cv.style.width = w + 'px'; cv.style.height = hh + 'px';
            }
            const x = cv.getContext('2d');
            x.setTransform(dpr, 0, 0, dpr, 0, 0);
            x.fillStyle = '#050c0b';
            x.fillRect(0, 0, w, hh);
            const a = 0.1 + 0.9 * Math.max(0, Math.min(240, lvl)) / 240;   // the VFD tops out at 240
            const r = dot * 0.36;
            for (let p = 0; p < 8; p++) {
                const g = Array.isArray(codes[p]) ? codes[p] : window.vfdGlyph(codes[p] ?? 32);   // or a raw glyph
                const ox = p * cell + (cell - dot * 5) / 2 + dot / 2, oy = (hh - dot * 7) / 2 + dot / 2;
                for (let col = 0; col < 5; col++) for (let row = 0; row < 7; row++) {
                    const on = (g[col] >> row) & 1;
                    x.beginPath();
                    x.arc(ox + col * dot, oy + row * dot, r, 0, 6.283);
                    if (on) { x.fillStyle = 'rgba(111,247,220,' + a + ')'; x.shadowColor = 'rgba(61,245,208,' + a + ')'; x.shadowBlur = dot * 1.2; }
                    else { x.fillStyle = '#0f2623'; x.shadowBlur = 0; }
                    x.fill();
                }
            }
            x.shadowBlur = 0;
        };
        window.vfdText = t => [...((t ?? '') + '        ').slice(0, 8)].map(window.vfdCode);
        // Animated digit change as digitflip.cpp draws it: 7 steps of 35 ms, one dot
        // row per step, all changed digits at once. st keeps the state per widget;
        // txt: the face text now, anim: 0 none, 1 down, 2 up. Returns codes/glyphs.
        window.vfdFlip = (st, txt, anim) => {
            const now = performance.now();
            if (st.cur !== undefined && txt !== st.cur) { st.from = st.cur; st.at = now; }
            st.cur = txt;
            const codes = window.vfdText(txt);
            const step = Math.floor((now - (st.at || 0)) / 35) + 1;
            if (!anim || !st.from || step >= 7) return codes;
            const old = window.vfdText(st.from);
            return codes.map((c, i) => {
                if (c === old[i]) return c;
                const a = window.vfdGlyph(old[i]), b = window.vfdGlyph(c);
                return a.map((col, x) => anim === 1 ? ((col << step) | (b[x] >> (7 - step))) & 0x7f
                                                    : ((col >> step) | (b[x] << (7 - step))) & 0x7f);
            });
        };
        // the clock face exactly as faceFormat() in face.cpp draws it
        window.vfdFace = (o, h, m, s) => {
            const z = n => (n < 10 ? '0' : '') + n;
            if (o.h12) { h %= 12; if (!h) h = 12; }
            const hh = (o.lead || h >= 10) ? z(h) : ' ' + h;
            const c = (o.blink && (s & 1)) ? ' ' : ':';
            return o.sec ? hh + c + z(m) + c + z(s) : ' ' + hh + c + z(m) + '  ';
        };
        // the date as faceDate() shows it (centred like Display_text)
        window.vfdDate = (fmt, d) => {
            const z = n => (n < 10 ? '0' : '') + n;
            const days = ['ВС', 'ПН', 'ВТ', 'СР', 'ЧТ', 'ПТ', 'СБ'];
            const mon = ['ЯНВ', 'ФЕВ', 'МАР', 'АПР', 'МАЙ', 'ИЮН', 'ИЮЛ', 'АВГ', 'СЕН', 'ОКТ', 'НОЯ', 'ДЕК'];
            const t = fmt == 1 ? days[d.getDay()] + ' ' + z(d.getDate()) + '.' + z(d.getMonth() + 1)
                : fmt == 2 ? d.getDate() + ' ' + mon[d.getMonth()]
                : z(d.getDate()) + '.' + z(d.getMonth() + 1) + '.' + z(d.getFullYear() % 100);
            return ' '.repeat((8 - t.length) >> 1) + t;
        };
        return h.length;
    })();

    constructor(data) {
        super(data);
        this.frames = [];
        this.ms = 150;
        this.cur = 0;
        this.sel = -1;
        this.playing = true;
        this.dirty = false;
        this.timer = null;
        this.parse(data.value);

        const mk = (tag, cls, txt) => {
            const e = document.createElement(tag);
            if (cls) e.className = cls;
            if (txt !== undefined) e.textContent = txt;
            return e;
        };
        this.mk = mk;
        const wrap = mk('div', 'vfda');

        // preview
        const pv = mk('div', 'vfda_pv');
        this.cv = mk('canvas', 'vfda_cv');
        pv.append(this.cv);
        const bar = mk('div', 'vfda_bar');
        this.btnPlay = mk('button', 'vfda_btn', '⏸');
        this.btnPlay.title = 'Пауза / пуск';
        this.btnPlay.onclick = () => { this.playing = !this.playing; this.sel = -1; this.renderList(); this.restart(); };
        this.info = mk('span', 'vfda_info');
        const sp = mk('input', 'vfda_speed');
        sp.type = 'range'; sp.min = 50; sp.max = 1000; sp.step = 10; sp.value = this.ms;
        this.spv = mk('span', 'vfda_info', this.ms + ' мс');
        sp.oninput = () => { this.ms = +sp.value; this.spv.textContent = this.ms + ' мс'; this.touch(); this.restart(); };
        this.sp = sp;
        bar.append(this.btnPlay, this.info, sp, this.spv);
        pv.append(bar);
        wrap.append(pv);

        // templates
        const tp = mk('div', 'vfda_tpl');
        const tpls = [
            ['Сердечко', () => this.bounce('<3')],
            ['Стрелка', () => this.slide('->')],
            ['Отскок', () => this.bounce('o')],
            ['Бегущая строка', () => {
                const t = prompt('Текст бегущей строки', 'Привет, друг');
                if (t) this.marquee(t);
            }],
            ['Мигание', () => {
                const t = prompt('Текст (до 8 символов)', 'uwu');
                if (t) this.blinkTpl(t.slice(0, 8));
            }],
            ['Заполнение', () => this.fill()],
        ];
        tp.append(mk('span', 'vfda_cap', 'Шаблоны:'));
        for (const [n, f] of tpls) {
            const b = mk('button', 'vfda_chip', n);
            b.onclick = () => {
                if (this.frames.length && !confirm('Заменить текущие кадры шаблоном?')) return;
                f();
            };
            tp.append(b);
        }
        wrap.append(tp);

        // frame list
        this.list = mk('div', 'vfda_list');
        wrap.append(this.list);
        // user characters ①..⑦ and the degree sign, inserted at the caret
        const pal = mk('div', 'vfda_tpl');
        pal.append(mk('span', 'vfda_cap', 'Вставить:'));
        this.palCv = [];
        for (const ch of ['①', '②', '③', '④', '⑤', '⑥', '⑦', '°']) {
            const b = mk('button', 'vfda_chip vfda_pal');
            b.title = ch;
            if (ch === '°') b.textContent = '°';
            else { const c = mk('canvas'); c.width = 10; c.height = 14; b.append(c); this.palCv.push([c, ch]); }
            b.onmousedown = e => e.preventDefault();   // keep the focus in the frame field
            b.onclick = () => this.insertChar(ch);
            pal.append(b);
        }
        wrap.append(pal);
        const add = mk('button', 'vfda_add', '+ кадр');
        add.onclick = () => {
            if (this.frames.length >= 32) return;
            const i = this.sel >= 0 ? this.sel + 1 : this.frames.length;
            this.frames.splice(i, 0, this.sel >= 0 ? this.frames[this.sel] : '');
            this.sel = i;
            this.touch(); this.renderList(true);
        };
        wrap.append(add);

        // actions
        const act = mk('div', 'vfda_act');
        this.status = mk('span', 'vfda_info');
        const show = mk('button', 'vfda_btn2', 'Показать на часах');
        show.onclick = () => this.sendValue('P' + this.pack());
        act.append(this.status, show);
        wrap.append(act);

        this.addChild(wrap);
        this.renderList();
        this.upd();
        setTimeout(() => { this.draw(); this.restart(); }, 0);
        window.addEventListener('resize', () => this.draw());
    }

    parse(v) {
        v = (v ?? '') + '';
        const nl = v.indexOf('\n');
        if (nl >= 0) {
            const m = parseInt(v.slice(0, nl));
            if (m >= 50 && m <= 1000) this.ms = m;
            v = v.slice(nl + 1);
        }
        this.frames = v.length ? v.split('|').map(f => f.slice(0, 8)).filter(f => f.length) : [];
        if (!this.frames.length) this.frames = ['<3', ' <3', '  <3'];
    }
    pack() {
        return this.ms + '\n' + this.frames.filter(f => f.length).join('|');
    }
    // changes are saved automatically shortly after the last edit
    touch() {
        this.dirty = true;
        this.upd();
        clearTimeout(this.saveT);
        this.saveT = setTimeout(() => { this.sendValue('S' + this.pack()); this.dirty = false; this.upd(); }, 800);
    }
    upd() {
        this.status.textContent = this.dirty ? 'Сохранение…' : 'Сохранено ✓';
        this.status.style.color = this.dirty ? '#e0a030' : '';
        this.btnPlay.textContent = this.playing ? '⏸' : '▶';
        const n = this.frames.length;
        const i = this.sel >= 0 ? this.sel : this.cur;
        this.info.textContent = n ? ((i % n) + 1) + ' / ' + n : '0 / 0';
    }
    restart() {
        clearInterval(this.timer);
        this.timer = setInterval(() => {
            if (!this.$root.isConnected) { clearInterval(this.timer); return; }
            if (!this.playing || this.sel >= 0 || !this.frames.length) return;
            this.cur = (this.cur + 1) % this.frames.length;
            this.draw();
            this.upd();
        }, this.ms);
        this.draw();
        this.upd();
    }

    // ----- templates -----
    pad(n) { return ' '.repeat(Math.max(0, n)); }
    setFrames(f) { this.frames = f.slice(0, 32); this.cur = 0; this.sel = -1; this.touch(); this.renderList(); this.draw(); }
    bounce(s) {
        const f = [], m = 8 - s.length;
        for (let i = 0; i <= m; i++) f.push(this.pad(i) + s);
        for (let i = m - 1; i > 0; i--) f.push(this.pad(i) + s);
        this.setFrames(f);
    }
    slide(s) {
        const f = [];
        for (let i = 0; i <= 8 - s.length; i++) f.push(this.pad(i) + s);
        this.setFrames(f);
    }
    marquee(t) {
        const s = this.pad(8) + t + this.pad(8), f = [];
        for (let i = 0; i + 8 <= s.length && f.length < 32; i++) f.push(s.slice(i, i + 8));
        this.setFrames(f);
    }
    blinkTpl(t) {
        const c = this.pad(Math.floor((8 - t.length) / 2)) + t;
        this.setFrames([c, ' ', c, ' ', c, c, c]);
    }
    fill() {
        const f = [];
        for (let i = 1; i <= 8; i++) f.push('#'.repeat(i));
        for (let i = 1; i <= 8; i++) f.push(this.pad(i) + '#'.repeat(8 - i));
        this.setFrames(f);
    }

    // ----- frame list -----
    renderList(focus) {
        this.list.replaceChildren();
        this.frames.forEach((fr, i) => {
            const row = this.mk('div', 'vfda_row' + (i === this.sel ? ' vfda_sel' : ''));
            row.append(this.mk('span', 'vfda_num', i + 1));
            const inp = this.mk('input', 'vfda_inp');
            inp.value = fr;
            inp.maxLength = 8;
            inp.spellcheck = false;
            inp.onfocus = () => { this.sel = i; this.lastInp = inp; this.highlight(); this.draw(); this.upd(); };
            inp.onkeyup = inp.onclick = inp.onblur = () => { this.caret = inp.selectionStart; };
            inp.oninput = () => {
                inp.value = inp.value.replace(/\|/g, '');
                this.frames[i] = inp.value;
                this.touch(); this.draw();
            };
            row.append(inp);
            const btn = (t, title, fn) => {
                const b = this.mk('button', 'vfda_ibtn', t);
                b.title = title;
                b.onclick = (e) => { e.stopPropagation(); fn(); this.touch(); this.renderList(); this.draw(); };
                row.append(b);
            };
            btn('↑', 'Выше', () => { if (i > 0) { [this.frames[i - 1], this.frames[i]] = [this.frames[i], this.frames[i - 1]]; this.sel = i - 1; } });
            btn('↓', 'Ниже', () => { if (i < this.frames.length - 1) { [this.frames[i + 1], this.frames[i]] = [this.frames[i], this.frames[i + 1]]; this.sel = i + 1; } });
            btn('⧉', 'Копия', () => { if (this.frames.length < 32) { this.frames.splice(i + 1, 0, fr); this.sel = i + 1; } });
            btn('✕', 'Удалить', () => { this.frames.splice(i, 1); this.sel = -1; this.cur = 0; });
            this.list.append(row);
            if (focus && i === this.sel) setTimeout(() => inp.focus(), 0);
        });
    }
    insertChar(ch) {
        const inp = this.lastInp;
        if (!inp || !inp.isConnected) return;
        const pos = Math.min(this.caret ?? inp.value.length, inp.value.length);
        inp.value = (inp.value.slice(0, pos) + ch + inp.value.slice(pos)).slice(0, 8);
        this.frames[this.sel] = inp.value;
        this.touch(); this.draw();
        inp.focus();
        inp.setSelectionRange(pos + 1, pos + 1);
        this.caret = pos + 1;
    }
    drawPalette() {
        for (const [c, ch] of this.palCv || []) {
            const x = c.getContext('2d'), g = window.vfdGlyph(window.vfdCode(ch));
            x.clearRect(0, 0, 10, 14);
            x.fillStyle = '#3df5d0';
            for (let col = 0; col < 5; col++) for (let row = 0; row < 7; row++) if ((g[col] >> row) & 1) x.fillRect(col * 2, row * 2, 2, 2);
        }
    }
    highlight() {
        Array.from(this.list.children).forEach((r, i) => r.classList.toggle('vfda_sel', i === this.sel));
    }

    // ----- dot matrix preview -----
    glyph(ch) { return window.vfdGlyph(window.vfdCode(ch)); }
    draw() {
        this.drawPalette();
        const cv = this.cv;
        const w = Math.max(240, cv.parentElement ? cv.parentElement.clientWidth - 24 : 320);
        const cell = w / 8, dot = Math.min(cell / 6.5, 9);
        const h = Math.round(dot * 9.5);
        const dpr = window.devicePixelRatio || 1;
        cv.width = w * dpr; cv.height = h * dpr;
        cv.style.width = w + 'px'; cv.style.height = h + 'px';
        const x = cv.getContext('2d');
        x.scale(dpr, dpr);
        x.fillStyle = '#050c0b';
        x.fillRect(0, 0, w, h);
        const n = this.frames.length;
        const idx = this.sel >= 0 ? this.sel : (n ? this.cur % n : 0);
        const txt = ((n ? this.frames[idx] : '') + '        ').slice(0, 8);
        const r = dot * 0.36;
        for (let p = 0; p < 8; p++) {
            const g = this.glyph(txt[p]);
            const ox = p * cell + (cell - dot * 5) / 2 + dot / 2;
            const oy = (h - dot * 7) / 2 + dot / 2;
            for (let col = 0; col < 5; col++) {
                for (let row = 0; row < 7; row++) {
                    const on = (g[col] >> row) & 1;
                    x.beginPath();
                    x.arc(ox + col * dot, oy + row * dot, r, 0, 6.283);
                    if (on) {
                        x.fillStyle = '#6ff7dc';
                        x.shadowColor = '#3df5d0';
                        x.shadowBlur = dot * 1.2;
                    } else {
                        x.fillStyle = '#0f2623';
                        x.shadowBlur = 0;
                    }
                    x.fill();
                }
            }
        }
        x.shadowBlur = 0;
    }

    update(v) {
        if (this.dirty) return;
        this.parse(v);
        this.sp.value = this.ms;
        this.spv.textContent = this.ms + ' мс';
        this.renderList();
        this.restart();
    }

    static css = `
.vfda { display: flex; flex-direction: column; gap: 10px; width: 100%; margin-top: 8px; }
.vfda_pv { background: #0a1412; border-radius: 12px; padding: 12px; box-shadow: inset 0 0 0 1px #1d3a35; }
.vfda_cv { display: block; border-radius: 6px; }
.vfda_bar { display: flex; align-items: center; gap: 10px; margin-top: 10px; color: #9fd9cc; }
.vfda_speed { flex: 1; accent-color: #3df5d0; }
.vfda_info { font-size: 13px; opacity: .85; white-space: nowrap; }
.vfda_btn { background: #1d3a35; color: #bff; border: none; border-radius: 8px; width: 36px; height: 30px; cursor: pointer; font-size: 15px; }
.vfda_tpl { display: flex; flex-wrap: wrap; gap: 6px; align-items: center; }
.vfda_cap { font-size: 13px; opacity: .7; margin-right: 2px; }
.vfda_chip { border: 1px solid #3df5d066; background: transparent; color: inherit; border-radius: 14px; padding: 4px 10px; cursor: pointer; font-size: 13px; }
.vfda_chip:hover { background: #3df5d022; }
.vfda_list { display: flex; flex-direction: column; gap: 4px; max-height: 320px; overflow-y: auto; }
.vfda_row { display: flex; align-items: center; gap: 4px; padding: 3px 6px; border-radius: 8px; }
.vfda_sel { background: #3df5d01f; box-shadow: inset 3px 0 0 #3df5d0; }
.vfda_num { width: 22px; font-size: 12px; opacity: .6; text-align: right; }
.vfda_inp { flex: 1; min-width: 0; font-family: ui-monospace, Consolas, monospace; font-size: 16px; letter-spacing: 3px; white-space: pre; padding: 5px 8px; border-radius: 6px; border: 1px solid #8884; background: transparent; color: inherit; }
.vfda_inp:focus { outline: none; border-color: #3df5d0; }
.vfda_ibtn { border: none; background: transparent; color: inherit; opacity: .6; cursor: pointer; width: 26px; height: 26px; border-radius: 6px; font-size: 14px; }
.vfda_ibtn:hover { opacity: 1; background: #8882; }
.vfda_add { align-self: flex-start; border: 1px dashed #8888; background: transparent; color: inherit; border-radius: 8px; padding: 5px 12px; cursor: pointer; }
.vfda_act { display: flex; align-items: center; gap: 8px; flex-wrap: wrap; justify-content: flex-end; }
.vfda_act .vfda_info { flex: 1; }
.vfda_btn2 { border: 1px solid #3df5d0; background: transparent; color: inherit; border-radius: 8px; padding: 7px 14px; cursor: pointer; }
.vfda_main { background: #3df5d0; color: #042; font-weight: 600; }
.vfda_pal { padding: 4px 7px; line-height: 0; }
.vfda_pal canvas { display: block; }
`;
}
class VfdFx extends WidgetBase {
    constructor(data) {
        super(data);
        const p = ((data.value ?? '') + '').split(',').map(Number);
        this.mode = p[0] || 0;
        this.cont = !!p[1];
        this.ival = p[2] || 30;
        this.lv = [[p[3] ?? 40, p[4] ?? 255], [p[5] ?? 0, p[6] ?? 255]];
        this.base = p[7] ?? 200;
        this.dirty = false;
        this.t0 = performance.now();

        const mk = (tag, cls, txt) => {
            const e = document.createElement(tag);
            if (cls) e.className = cls;
            if (txt !== undefined) e.textContent = txt;
            return e;
        };
        const wrap = mk('div', 'vfdx');

        const pv = mk('div', 'vfdx_pv');
        this.cv = mk('canvas', 'vfdx_cv');
        this.gr = mk('canvas', 'vfdx_gr');
        this.cap = mk('div', 'vfdx_cap');
        pv.append(this.cv, this.gr, this.cap);
        wrap.append(pv);

        // effect choice
        const seg = mk('div', 'vfdx_seg');
        this.segBtns = ['Выкл', 'Дыхание', 'Мигание'].map((t, i) => {
            const b = mk('button', 'vfdx_sbtn', t);
            b.onclick = () => { this.mode = i; this.touch(); this.sync(); };
            seg.append(b);
            return b;
        });
        wrap.append(seg);

        // min / max
        const range = (label, k) => {
            const row = mk('div', 'vfdx_row');
            const r = mk('input', 'vfdx_rng');
            r.type = 'range'; r.min = 0; r.max = 255;
            const v = mk('span', 'vfdx_val');
            r.oninput = () => { this.lv[this.mode - 1][k] = +r.value; v.textContent = r.value; this.touch(); };
            row.append(mk('span', 'vfdx_lbl', label), r, v);
            return { row, r, v };
        };
        this.rMin = range('Минимум', 0);
        this.rMax = range('Максимум', 1);
        this.rows = mk('div', 'vfdx_rows');
        this.rows.append(this.rMin.row, this.rMax.row);

        // repeat
        const rep = mk('div', 'vfdx_row');
        const cl = mk('label', 'vfdx_chk');
        this.cb = mk('input');
        this.cb.type = 'checkbox';
        this.cb.onchange = () => { this.cont = this.cb.checked; this.touch(); this.sync(); };
        cl.append(this.cb, document.createTextNode(' непрерывно'));
        this.iv = mk('input', 'vfdx_num');
        this.iv.type = 'number'; this.iv.min = 1; this.iv.max = 3600;
        this.iv.oninput = () => { this.ival = Math.max(1, Math.min(3600, +this.iv.value || 1)); this.touch(); this.sync(); };
        this.ivl = mk('span', 'vfdx_lbl', 'или раз в');
        rep.append(cl, this.ivl, this.iv, mk('span', 'vfdx_lbl', 'с'));
        this.rows.append(rep);
        wrap.append(this.rows);

        const act = mk('div', 'vfdx_act');
        this.status = mk('span', 'vfdx_st');
        const show = mk('button', 'vfdx_btn', 'Показать на часах');
        show.onclick = () => this.sendValue('P' + this.pack());
        act.append(this.status, show);
        wrap.append(act);

        this.addChild(wrap);
        this.sync();
        const tick = () => {
            if (!this.$root.isConnected) return;
            this.frame();
            requestAnimationFrame(tick);
        };
        setTimeout(tick, 0);
    }

    pack() {
        return [this.mode, this.cont ? 1 : 0, this.ival, this.lv[0][0], this.lv[0][1], this.lv[1][0], this.lv[1][1]].join(',');
    }
    touch() {
        this.dirty = true;
        this.t0 = performance.now();
        this.sync();
        clearTimeout(this.saveT);
        this.saveT = setTimeout(() => { this.sendValue('S' + this.pack()); this.dirty = false; this.sync(); }, 600);
    }
    sync() {
        this.segBtns.forEach((b, i) => b.classList.toggle('vfdx_on', i === this.mode));
        this.rows.style.display = this.mode ? '' : 'none';
        if (this.mode) {
            const l = this.lv[this.mode - 1];
            this.rMin.r.value = l[0]; this.rMin.v.textContent = l[0];
            this.rMax.r.value = l[1]; this.rMax.v.textContent = l[1];
        }
        this.cb.checked = this.cont;
        this.iv.value = this.ival;
        this.iv.disabled = this.cont;
        this.ivl.style.opacity = this.cont ? .4 : 1;
        this.status.textContent = this.dirty ? 'Сохранение…' : 'Сохранено ✓';
        this.status.style.color = this.dirty ? '#e0a030' : '';
        this.plan = this.timeline();
    }

    // Same timing as the firmware: a fade moves 1 step per 10 ms,
    // breathing holds 100 ms at each end, blinking switches every 150 ms.
    timeline() {
        const s = [], b = this.base;
        const fade = (a, z) => s.push({ d: Math.abs(z - a) * 10, a, z });
        const hold = (v, d) => s.push({ d, a: v, z: v });
        if (this.mode === 1) {
            const [lo, hi] = this.lv[0];
            fade(b, lo); hold(lo, 100); fade(lo, hi); hold(hi, 100); fade(hi, b);
        } else if (this.mode === 2) {
            const [lo, hi] = this.lv[1];
            for (let i = 0; i < 6; i++) hold(i % 2 ? hi : lo, 150);
        }
        const dur = s.reduce((a, x) => a + x.d, 0);
        const gap = this.mode === 0 ? 2000 : this.cont ? 30 : Math.min(this.ival * 1000, 2500);
        return { s, dur, gap };
    }
    levelAt(t) {
        for (const x of this.plan.s) {
            if (t < x.d) return x.a + (x.z - x.a) * (x.d ? t / x.d : 1);
            t -= x.d;
        }
        return this.base;
    }

    frame() {
        const P = this.plan, cyc = P.dur + P.gap;
        const t = (performance.now() - this.t0) % cyc;
        const lvl = this.mode ? this.levelAt(t) : this.base;
        const d = new Date(), z = n => (n < 10 ? '0' : '') + n;
        this.dots(this.cv, z(d.getHours()) + ':' + z(d.getMinutes()) + ':' + z(d.getSeconds()), lvl);
        this.graph(t, cyc);
        let c;
        if (!this.mode) c = 'Эффект выключен, яркость ' + this.base;
        else {
            const n = this.mode === 1 ? 'Дыхание' : 'Мигание';
            const len = (P.dur / 1000).toFixed(1);
            c = n + ': ' + len + ' с, ' + (this.cont ? 'непрерывно' : 'на часах раз в ' + this.ival + ' с') +
                ' · сейчас ' + Math.round(lvl);
        }
        this.cap.textContent = c;
    }

    graph(t, cyc) {
        const cv = this.gr, w = cv.clientWidth || 300, h = 46, dpr = window.devicePixelRatio || 1;
        if (cv.width !== Math.round(w * dpr)) { cv.width = Math.round(w * dpr); cv.height = Math.round(h * dpr); }
        cv.style.height = h + 'px';
        const x = cv.getContext('2d');
        x.setTransform(dpr, 0, 0, dpr, 0, 0);
        x.clearRect(0, 0, w, h);
        const Y = v => h - 3 - v / 255 * (h - 6);
        x.strokeStyle = '#1d3a35'; x.lineWidth = 1;
        x.beginPath(); x.moveTo(0, Y(this.base)); x.lineTo(w, Y(this.base)); x.stroke();
        x.strokeStyle = '#3df5d0'; x.lineWidth = 2; x.beginPath();
        for (let i = 0; i <= w; i++) {
            const tt = i / w * cyc, v = this.mode ? this.levelAt(tt) : this.base;
            if (i) x.lineTo(i, Y(v)); else x.moveTo(i, Y(v));
        }
        x.stroke();
        const px = t / cyc * w;
        x.fillStyle = '#e0a030'; x.fillRect(px - 1, 0, 2, h);
    }

    glyph(ch) { return window.vfdGlyph(window.vfdCode(ch)); }
    dots(cv, text, lvl) { window.vfdDraw(cv, window.vfdText(text), lvl); }

    update(v) {}

    static css = `
.vfdx { display: flex; flex-direction: column; gap: 10px; width: 100%; margin-top: 8px; }
.vfdx_pv { background: #0a1412; border-radius: 12px; padding: 12px; box-shadow: inset 0 0 0 1px #1d3a35; display: flex; flex-direction: column; gap: 8px; }
.vfdx_cv { display: block; border-radius: 6px; }
.vfdx_gr { display: block; width: 100%; }
.vfdx_cap { color: #9fd9cc; font-size: 13px; }
.vfdx_seg { display: flex; gap: 6px; }
.vfdx_sbtn { flex: 1; border: 1px solid #3df5d066; background: transparent; color: inherit; border-radius: 8px; padding: 7px 4px; cursor: pointer; }
.vfdx_on { background: #3df5d0; color: #042; border-color: #3df5d0; font-weight: 600; }
.vfdx_rows { display: flex; flex-direction: column; gap: 6px; }
.vfdx_row { display: flex; align-items: center; gap: 8px; flex-wrap: wrap; }
.vfdx_lbl { font-size: 13px; opacity: .8; }
.vfdx_row > .vfdx_lbl:first-child { min-width: 76px; }
.vfdx_rng { flex: 1; accent-color: #3df5d0; min-width: 120px; }
.vfdx_val { width: 32px; text-align: right; font-variant-numeric: tabular-nums; font-size: 13px; }
.vfdx_chk { font-size: 14px; display: flex; align-items: center; gap: 4px; cursor: pointer; }
.vfdx_chk input { accent-color: #3df5d0; width: 18px; height: 18px; }
.vfdx_num { width: 70px; padding: 4px 6px; border-radius: 6px; border: 1px solid #8884; background: transparent; color: inherit; }
.vfdx_act { display: flex; align-items: center; gap: 8px; flex-wrap: wrap; justify-content: flex-end; }
.vfdx_st { flex: 1; font-size: 13px; opacity: .85; white-space: nowrap; }
.vfdx_btn { border: 1px solid #3df5d0; background: transparent; color: inherit; border-radius: 8px; padding: 7px 14px; cursor: pointer; }
.vfdx_main { background: #3df5d0; color: #042; font-weight: 600; }
`;
}

class VfdWx extends WidgetBase {
    constructor(data) {
        super(data);
        const v = ((data.value ?? '') + '').split('\n');
        this.every = +v[0] || 1;
        this.hold = +v[1] || 2500;
        this.fmt = +v[2] || 0;
        this.plus = v[3] === '1';
        this.desc = v[4] !== '0';
        this.layout = +v[5] || 0;
        this.real = v[6] === '1';
        this.temp = this.real ? +v[7] : -4;
        this.textEn = this.real ? (v[8] || '') : 'Clouds';
        this.items = +v[9] || 0;
        this.lang = +v[10] || 0;
        this.textRu = this.real ? (v[11] || '') : 'пасмурно';
        this.full = v[19] === '1';
        this.fullRu = this.real ? (v[20] || this.textRu) : 'облачно с прояснениями';
        this.fullEn = this.real ? (v[21] || this.textEn) : 'Clouds';
        const real = this.real;
        this.wx = { feels: real ? +v[12] : -7, hum: real ? +v[13] : 85, wind: real ? +v[14] : 3, press: real ? +v[15] : 751,
            fc: real ? v[16] === '1' : true, fmin: real ? +v[17] : -5, fmax: real ? +v[18] : -2 };
        this.dirty = false;

        const mk = (tag, cls, txt) => {
            const e = document.createElement(tag);
            if (cls) e.className = cls;
            if (txt !== undefined) e.textContent = txt;
            return e;
        };
        this.mk = mk;
        const wrap = mk('div', 'vfdx');
        const pv = mk('div', 'vfdx_pv');
        this.cv = mk('canvas', 'vfdx_cv');
        this.cap = mk('div', 'vfdx_cap');
        pv.append(this.cv, this.cap);
        wrap.append(pv);

        const rows = mk('div', 'vfdx_rows');
        const row = (label, ...els) => { const r = mk('div', 'vfdx_row'); r.append(mk('span', 'vfdx_lbl', label), ...els); rows.append(r); return r; };
        const chips = (opts, get, set) => {
            const box = mk('div', 'vfdx_seg');
            const bs = opts.map((t, i) => {
                const b = mk('button', 'vfdx_sbtn', t);
                b.onclick = () => { set(i); this.touch(); };
                box.append(b);
                return b;
            });
            this.syncers.push(() => bs.forEach((b, i) => b.classList.toggle('vfdx_on', i === get())));
            return box;
        };
        const num = (min, max, step, get, set) => {
            const n = mk('input', 'vfdx_num');
            n.type = 'number'; n.min = min; n.max = max; n.step = step;
            n.oninput = () => { set(Math.max(min, Math.min(max, +n.value || min))); this.touch(false); };
            this.syncers.push(() => { if (document.activeElement !== n) n.value = get(); });
            return n;
        };
        const chk = (label, get, set) => {
            const l = mk('label', 'vfdx_chk');
            const c = mk('input');
            c.type = 'checkbox';
            c.onchange = () => { set(c.checked); this.touch(); };
            this.syncers.push(() => { c.checked = get(); });
            l.append(c, document.createTextNode(' ' + label));
            return l;
        };
        this.syncers = [];
        row('Формат', chips(['-4°C', '-4°', '-4C'], () => this.fmt, i => this.fmt = i));
        row('Порядок', chips(['по очереди', 'одной строкой'], () => this.layout, i => this.layout = i));
        row('', chk('«+» в тепло', () => this.plus, c => this.plus = c));
        row('Описание', chk('показывать', () => this.desc, c => this.desc = c),
            chips(['по-русски', 'English'], () => this.lang, i => this.lang = i));
        row('', chips(['короткое (до 8 знаков)', 'полное, с прокруткой'], () => this.full ? 1 : 0, i => this.full = i === 1));
        const bit = (label, b) => chk(label, () => !!(this.items & b), c => this.items = c ? this.items | b : this.items & ~b);
        row('Ещё', bit('ощущается', 2), bit('влажность', 4), bit('ветер', 8));
        row('', bit('давление', 16), bit('прогноз на 12 ч', 32));
        const hr = mk('input', 'vfdx_rng');
        hr.type = 'range'; hr.min = 1000; hr.max = 8000; hr.step = 250;
        const hv = mk('span', 'vfdx_val');
        hr.oninput = () => { this.hold = +hr.value; this.touch(false); };
        this.syncers.push(() => { hr.value = this.hold; hv.textContent = (this.hold / 1000).toFixed(this.hold % 1000 ? 2 : 0).replace(/0$/, '') + ' с'; });
        hv.style.width = '44px';
        row('Время показа', hr, hv);
        row('Показывать', mk('span', 'vfdx_lbl', 'каждые'), num(1, 60, 1, () => this.every, x => this.every = x), mk('span', 'vfdx_lbl', 'мин'));
        const tr = mk('input', 'vfdx_rng');
        tr.type = 'range'; tr.min = -30; tr.max = 40;
        const tv = mk('span', 'vfdx_val');
        tr.oninput = () => { this.temp = +tr.value; this.restart(); };
        this.syncers.push(() => { tr.value = this.temp; tv.textContent = this.temp; });
        row('Проверить t°', tr, tv);
        wrap.append(rows);

        const act = mk('div', 'vfdx_act');
        this.status = mk('span', 'vfdx_st');
        const show = mk('button', 'vfdx_btn', 'Показать на часах');
        show.onclick = () => this.sendValue('P' + this.pack());
        act.append(this.status, show);
        wrap.append(act);

        this.addChild(wrap);
        this.restart();
        const tick = () => {
            if (!this.$root.isConnected) return;
            this.frame();
            requestAnimationFrame(tick);
        };
        setTimeout(tick, 0);
    }

    pack() {
        return [this.every, this.hold, this.fmt, this.plus ? 1 : 0, this.desc ? 1 : 0, this.layout, this.temp, this.items, this.lang, this.full ? 1 : 0].join('\n');
    }
    touch(restart = true) {
        this.dirty = true;
        if (restart) this.restart(); else { this.sync(); this.seq = this.build(); }
        clearTimeout(this.saveT);
        this.saveT = setTimeout(() => { this.sendValue('S' + this.pack()); this.dirty = false; this.sync(); }, 600);
    }
    restart() { this.t0 = performance.now(); this.seq = this.build(); this.sync(); }
    sync() {
        this.syncers.forEach(f => f());
        this.status.textContent = this.dirty ? 'Сохранение…' : 'Сохранено ✓';
        this.status.style.color = this.dirty ? '#e0a030' : '';
    }
    tempText(v = this.temp) {
        const t = Math.round(v);
        return (this.plus && t > 0 ? '+' : '') + t + ['°C', '°', 'C'][this.fmt];
    }
    // same order and texts as queueWeather() in weather.cpp
    list() {
        const w = this.wx, sn = v => (this.plus && v > 0 ? '+' : '') + v, l = [this.tempText()];
        const d = this.full ? (this.lang ? this.fullEn : this.fullRu) : (this.lang ? this.textEn : this.textRu);
        if (this.desc && d) l.push(d);
        // drop the space after the label / the degree sign when 8 characters are not enough
        const lb = (a, v) => (a + ' ' + v).length > 8 ? a + v : a + ' ' + v;
        if (this.items & 2) l.push(lb('ОЩ', this.tempText(w.feels)));
        if (this.items & 4) l.push(lb('ВЛ', w.hum + '%'));
        if (this.items & 8) l.push(lb('ВЕТ', w.wind + 'М/С'));
        if (this.items & 16) l.push(lb('Д', w.press + 'ММ'));
        if ((this.items & 32) && w.fc) { const f = sn(w.fmin) + '..' + sn(w.fmax); l.push(f.length < 8 ? f + '°' : f); }
        return l;
    }
    // Same as Display_text(): short text is centred and held, long text
    // shows its start for 700 ms, moves 1 char per 180 ms, holds the end 700 ms.
    frames(s) {
        const f = [];
        if (s.length <= 8) {
            f.push({ t: ' '.repeat((8 - s.length) >> 1) + s, d: this.hold });
        } else {
            const n = s.length - 8;
            for (let i = 0; i <= n; i++) f.push({ t: s.substr(i, 8), d: i === 0 || i === n ? 700 : 180 });
        }
        return f;
    }
    build() {
        const f = [{ t: null, d: 2500 }];   // the clock before the weather
        const l = this.list();
        if (this.layout === 1) f.push(...this.frames(l.join('  ')));
        else for (const t of l) f.push(...this.frames(t));
        return f;
    }
    frame() {
        const total = this.seq.reduce((a, x) => a + x.d, 0);
        let t = (performance.now() - this.t0) % total, cur = this.seq[0];
        for (const x of this.seq) { if (t < x.d) { cur = x; break; } t -= x.d; }
        const d = new Date(), z = n => (n < 10 ? '0' : '') + n;
        this.dots(this.cv, cur.t === null ? z(d.getHours()) + ':' + z(d.getMinutes()) + ':' + z(d.getSeconds()) : cur.t, 230);
        const m = d.getMinutes(), next = m - m % this.every + this.every;
        const nd = new Date(d); nd.setMinutes(next, 0, 0);
        this.cap.textContent = (this.real ? 'Сейчас на часах: ' : 'Пример (погода ещё не получена): ') +
            'показ ' + ((total - 2500) / 1000).toFixed(1) + ' с, следующий в ' + z(nd.getHours()) + ':' + z(nd.getMinutes());
    }

    glyph(ch) { return window.vfdGlyph(window.vfdCode(ch)); }
    dots(cv, text, lvl) { window.vfdDraw(cv, window.vfdText(text), lvl); }

    update(v) {}

    static css = ``;
}
class VfdMirror extends WidgetBase {
    constructor(data) {
        super(data);
        const pv = document.createElement('div');
        pv.className = 'vfdx_pv';
        this.cv = document.createElement('canvas');
        this.cv.className = 'vfdx_cv';
        this.cap = document.createElement('div');
        this.cap.className = 'vfdx_cap';
        pv.append(this.cv, this.cap);
        if (this.$row) this.$row.style.display = 'none';   // the group title is enough
        this.addChild(pv);
        this.update(data.value);
        const tick = () => {
            if (!this.$root.isConnected) return;
            this.frame();
            requestAnimationFrame(tick);
        };
        setTimeout(tick, 0);
    }
    // "<clock 0|1>,<brightness>,<local seconds of day>,<codes hex>"
    update(v) {
        const p = ((v ?? '') + '').split(',');
        this.clock = p[0] === '1';
        this.off = p[0] === '2';
        this.face = { sec: p[4] !== '0', blink: p[5] === '1', h12: p[6] === '1', lead: p[7] !== '0' };
        this.anim = +p[8] || 0;   // «Смена цифр», played the same way as on the clock
        this.lvl = +p[1] || 0;
        this.sec = +p[2] || 0;
        this.codes = [];
        const hx = p[3] || '';
        for (let i = 0; i + 1 < hx.length; i += 2) this.codes.push(parseInt(hx.substr(i, 2), 16));
        // holiday theme: what CGRAM codes 1..7 hold now, and the decorations on the face
        const cg = p[9] || '';
        this.cg = cg.length >= 70 ? [...Array(7)].map((_, k) => [...Array(5)].map((_, c) => parseInt(cg.substr((k * 5 + c) * 2, 2), 16))) : null;
        const ov = p[10] || '';
        this.ov = ov.length >= 16 ? [...Array(8)].map((_, i) => parseInt(ov.substr(i * 2, 2), 16)) : null;
        this.at = performance.now();
    }
    frame() {
        let codes = this.codes;
        if (this.clock) {
            const s = Math.floor(this.sec + (performance.now() - this.at) / 1000) % 86400;
            this.flipSt = this.flipSt || {};
            codes = window.vfdFlip(this.flipSt, window.vfdFace(this.face, Math.floor(s / 3600), Math.floor(s / 60) % 60, s % 60), this.anim);
            if (this.ov) codes = codes.map((c, i) => this.ov[i] === 255 ? c : this.ov[i]);
        } else {
            this.flipSt = {};   // a message: the next clock face starts without a flip, as on the clock
        }
        if (this.cg) codes = codes.map(c => (typeof c === 'number' && c >= 1 && c <= 7) ? this.cg[c - 1] : c);
        window.vfdDraw(this.cv, this.off ? window.vfdText('') : codes, this.off ? 0 : this.lvl);
        this.cap.textContent = this.off ? 'Дисплей выключен (ночь или Home Assistant)' :
            (this.clock ? 'Часы' : 'Сообщение или анимация') + ' · яркость ' + this.lvl;
    }
    static css = ``;
}
// Holiday theme on the home page: a banner, and a class on <body> that the
// CSS below turns into the theme's look. Empty value = no theme (all removed).
// A new theme: a "vfdh_<key>" block in the CSS (key from holiday.cpp).
class VfdHoliday extends WidgetBase {
    constructor(data) {
        super(data);
        if (this.$row) this.$row.style.display = 'none';
        this.box = document.createElement('div');
        this.box.className = 'vfdh_banner';
        this.addChild(this.box);
        this.update(data.value);
    }
    update(v) {
        const p = ((v ?? '') + '').split('\n');
        const key = (p[0] || '').replace(/[^a-z0-9_]/g, '');
        const b = document.body;
        [...b.classList].forEach(c => { if (c.startsWith('vfdh_') && c !== 'vfdh_' + key) b.classList.remove(c); });
        if (key) b.classList.add('vfdh_' + key);
        const card = this.$root && this.$root.closest('.row');
        if (card) card.style.display = key ? '' : 'none';
        this.box.textContent = '';
        if (!key) return;
        const t = document.createElement('div');
        t.className = 'vfdh_title';
        t.textContent = p[1] || '';
        const s = document.createElement('div');
        s.className = 'vfdh_text';
        s.textContent = p[2] || '';
        this.box.append(t, s);
    }
    static css = `
.vfdh_banner { position: relative; overflow: hidden; border-radius: 10px; padding: 16px 14px 12px; color: #fff; }
.vfdh_title { font-size: 20px; font-weight: 700; }
.vfdh_text { font-size: 15px; margin-top: 3px; opacity: .95; }
body.vfdh_newyear { --accent: #d6343f; --vfdh_snow: #9ec3e0; }
body.theme_dark.vfdh_newyear { --vfdh_snow: #ffffff; }
.vfdh_newyear .vfdh_banner { background: linear-gradient(135deg, #0d4a2e, #1b7346 55%, #a51d2a); }
.vfdh_newyear .vfdh_title::before { content: '🎄 '; }
.vfdh_newyear .vfdh_banner::before { content: ''; position: absolute; left: 0; right: 0; top: 0; height: 9px;
    background: radial-gradient(circle at 10px 4px, #ffd54a 3px, transparent 4px) 0 0 / 40px 9px,
                radial-gradient(circle at 30px 4px, #ff6b6b 3px, transparent 4px) 0 0 / 40px 9px;
    animation: vfdh_blink 1.6s steps(2) infinite; }
@keyframes vfdh_blink { 50% { filter: brightness(.45); } }
body.vfdh_newyear::before, body.vfdh_newyear::after { content: ''; position: fixed; left: 0; right: 0; top: -240px; bottom: 0;
    pointer-events: none; z-index: 5; opacity: .75;
    background-image: radial-gradient(circle at 23px 31px, var(--vfdh_snow) 2px, transparent 3px),
                      radial-gradient(circle at 151px 67px, var(--vfdh_snow) 1.5px, transparent 2.5px),
                      radial-gradient(circle at 87px 118px, var(--vfdh_snow) 2.5px, transparent 3.5px),
                      radial-gradient(circle at 203px 162px, var(--vfdh_snow) 1.5px, transparent 2.5px),
                      radial-gradient(circle at 52px 199px, var(--vfdh_snow) 1px, transparent 2px),
                      radial-gradient(circle at 178px 226px, var(--vfdh_snow) 2px, transparent 3px);
    background-size: 240px 240px; animation: vfdh_snow 16s linear infinite; }
body.vfdh_newyear::after { top: -160px; background-size: 160px 160px; background-position: 70px 40px; opacity: .45; animation: vfdh_snow2 9s linear infinite; }
@keyframes vfdh_snow { to { transform: translateY(240px); } }
@keyframes vfdh_snow2 { to { transform: translateY(160px); } }
@media (prefers-reduced-motion: reduce) { body.vfdh_newyear::before, body.vfdh_newyear::after, .vfdh_newyear .vfdh_banner::before { animation: none; } }
`;
}
class VfdFace extends WidgetBase {
    constructor(data) {
        super(data);
        const v = ((data.value ?? '') + '').split(',').map(Number);
        this.o = { sec: !!v[0], blink: !!v[1], h12: !!v[2], lead: !!v[3] };
        this.dateEvery = v[4] || 0;
        this.dateFmt = v[5] ?? 1;
        this.night = !!v[6];
        this.nStart = v[7] ?? 1;
        this.nEnd = v[8] ?? 7;
        this.anim = v[9] || 0;
        // holiday theme: [decoration, separator, separator "colon off"], as holidayFace() draws them
        const hg = ((data.value ?? '') + '').split(',')[10] || '';
        this.hol = hg.length >= 30 ? [0, 1, 2].map(k => [0, 1, 2, 3, 4].map(c => parseInt(hg.substr((k * 5 + c) * 2, 2), 16))) : null;
        this.t0 = performance.now();
        const mk = (tag, cls, txt) => {
            const e = document.createElement(tag);
            if (cls) e.className = cls;
            if (txt !== undefined) e.textContent = txt;
            return e;
        };
        this.syncers = [];
        const wrap = mk('div', 'vfdx');
        const pv = mk('div', 'vfdx_pv');
        this.cv = mk('canvas', 'vfdx_cv');
        this.cap = mk('div', 'vfdx_cap');
        pv.append(this.cv, this.cap);
        wrap.append(pv);
        const rows = mk('div', 'vfdx_rows');
        const row = (label, ...els) => { const r = mk('div', 'vfdx_row'); r.append(mk('span', 'vfdx_lbl', label), ...els); rows.append(r); return r; };
        const chk = (label, get, set) => {
            const l = mk('label', 'vfdx_chk'), c = mk('input');
            c.type = 'checkbox';
            c.onchange = () => { set(c.checked); this.changed(); };
            this.syncers.push(() => { c.checked = get(); });
            l.append(c, document.createTextNode(' ' + label));
            return l;
        };
        const num = (min, max, get, set) => {
            const n = mk('input', 'vfdx_num');
            n.type = 'number'; n.min = min; n.max = max;
            n.oninput = () => { if (n.value === '') return; set(Math.max(min, Math.min(max, Math.round(+n.value)))); this.changed(); };
            this.syncers.push(() => { if (document.activeElement !== n) n.value = get(); });
            return n;
        };
        const chips = (opts, get, set) => {
            const box = mk('div', 'vfdx_seg');
            const bs = opts.map((t, i) => {
                const b = mk('button', 'vfdx_sbtn', t);
                b.onclick = () => { set(i); this.changed(); };
                box.append(b);
                return b;
            });
            this.syncers.push(() => bs.forEach((b, i) => b.classList.toggle('vfdx_on', i === get())));
            return box;
        };
        row('Время', chk('секунды', () => this.o.sec, c => this.o.sec = c), chk('мигающее двоеточие', () => this.o.blink, c => this.o.blink = c));
        row('', chk('12 часов', () => this.o.h12, c => this.o.h12 = c), chk('ноль впереди', () => this.o.lead, c => this.o.lead = c));
        const now = new Date();
        row('Дата', chips(['нет', ...[0, 1, 2].map(f => window.vfdDate(f, now).trim())],
            () => this.dateEvery ? this.dateFmt + 1 : 0,
            i => { if (i) { this.dateFmt = i - 1; if (!this.dateEvery) this.dateEvery = 5; } else this.dateEvery = 0; this.t0 = performance.now(); }));
        this.dateRow = row('', mk('span', 'vfdx_lbl', 'каждые'), num(1, 60, () => this.dateEvery || 5, x => this.dateEvery = x), mk('span', 'vfdx_lbl', 'мин, на 30-й секунде'));
        row('Смена цифр', chips(['сразу', 'вниз', 'вверх'], () => this.anim, i => this.anim = i));
        row('Ночью', chk('выключать дисплей', () => this.night, c => this.night = c));
        this.nightRow = row('', mk('span', 'vfdx_lbl', 'с'), num(0, 23, () => this.nStart, x => this.nStart = x),
            mk('span', 'vfdx_lbl', 'до'), num(0, 23, () => this.nEnd, x => this.nEnd = x), mk('span', 'vfdx_lbl', 'ч'));
        wrap.append(rows);
        const act = mk('div', 'vfdx_act');
        this.status = mk('span', 'vfdx_st', 'Сохраняется автоматически');
        this.showBtn = mk('button', 'vfdx_btn', 'Показать дату на часах');
        this.showBtn.onclick = () => this.sendValue('P' + this.pack());
        act.append(this.status, this.showBtn);
        wrap.append(act);
        this.addChild(wrap);
        this.sync();
        const tick = () => {
            if (!this.$root.isConnected) return;
            this.frame();
            requestAnimationFrame(tick);
        };
        setTimeout(tick, 0);
    }
    pack() {
        const o = this.o;
        return [o.sec, o.blink, o.h12, o.lead].map(b => b ? 1 : 0).concat([this.dateEvery, this.dateFmt, this.night ? 1 : 0, this.nStart, this.nEnd, this.anim]).join(',');
    }
    changed() {
        this.sync();
        this.status.textContent = 'Сохранение…';
        clearTimeout(this.saveT);
        this.saveT = setTimeout(() => { this.sendValue('S' + this.pack()); this.status.textContent = 'Сохранено ✓'; }, 600);
    }
    sync() {
        this.syncers.forEach(f => f());
        this.dateRow.style.display = this.dateEvery ? '' : 'none';
        this.nightRow.style.display = this.night ? '' : 'none';
        this.showBtn.style.display = this.dateEvery ? '' : 'none';
    }
    frame() {
        const d = new Date();
        // demo cycle: 5 s of clock, then the date for 3 s (the clock shows it every N minutes)
        const t = (performance.now() - this.t0) % 8000;
        const showDate = this.dateEvery && t >= 5000;
        const txt = showDate ? window.vfdDate(this.dateFmt, d) : window.vfdFace(this.o, d.getHours(), d.getMinutes(), d.getSeconds());
        window.vfdDraw(this.cv, this.holCodes(this.flipCodes(showDate ? null : txt), showDate, d), 230);
        let c = showDate ? 'Дата: на часах каждые ' + this.dateEvery + ' мин' : 'Так часы показывают время';
        if (this.hol && !showDate) c += ' · праздничная тема';
        if (this.night) c += ' · ночью с ' + this.nStart + ' до ' + this.nEnd + ' ч дисплей выключен';
        this.cap.textContent = c;
    }
    // same digit change as digitflip.cpp: 7 steps of 35 ms, one dot row per step
    flipCodes(txt) {
        this.flipSt = this.flipSt || {};
        if (txt === null) { this.flipSt = {}; return window.vfdText(window.vfdDate(this.dateFmt, new Date())); }
        return window.vfdFlip(this.flipSt, txt, this.anim);
    }
    // holiday decorations (holiday.cpp, holidayFace): the colons become the theme's
    // separator, without seconds the theme's symbol stands at the free ends
    holCodes(codes, showDate, d) {
        if (!this.hol || showDate) return codes;
        const out = codes.slice();
        const sep = this.hol[(this.o.blink && d.getSeconds() % 2) ? 2 : 1];
        if (this.o.sec) { out[2] = out[5] = sep; }
        else {
            out[3] = sep;
            for (const i of [0, 6]) if (out[i] === 32) out[i] = this.hol[0];
        }
        return out;
    }
    update(v) {}
    static css = ``;
}
class VfdBackup extends WidgetBase {
    constructor(data) {
        super(data);
        if (this.$row) this.$row.style.display = 'none';
        const mk = (tag, cls, txt) => {
            const e = document.createElement(tag);
            if (cls) e.className = cls;
            if (txt !== undefined) e.textContent = txt;
            return e;
        };
        const wrap = mk('div', 'vfdx');
        const r1 = mk('div', 'vfdx_row');
        const l = mk('label', 'vfdx_chk');
        const sec = mk('input');
        sec.type = 'checkbox';
        l.append(sec, document.createTextNode(' вместе с паролем Wi-Fi и API-ключом'));
        r1.append(l);
        const act = mk('div', 'vfdx_act');
        this.status = mk('span', 'vfdx_st', 'Файл со всеми настройками часов');
        const down = mk('button', 'vfdx_btn', 'Скачать файл');
        down.onclick = () => {
            const a = mk('a');
            a.href = this.url('backup', 'secrets=' + (sec.checked ? 1 : 0));
            a.download = 'vfd-clock-settings.json';
            document.body.append(a); a.click(); a.remove();
        };
        const pick = mk('input');
        pick.type = 'file'; pick.accept = '.json,application/json'; pick.style.display = 'none';
        const up = mk('button', 'vfdx_btn', 'Восстановить из файла');
        up.onclick = () => pick.click();
        pick.onchange = async () => {
            const f = pick.files[0];
            pick.value = '';
            if (!f) return;
            let txt;
            try { txt = await f.text(); const j = JSON.parse(txt); if (j.vfd_clock_backup !== 1) throw 0; }
            catch (e) { this.say('Это не файл настроек часов', true); return; }
            if (!confirm('Заменить настройки часов настройками из файла? Часы перезагрузятся.')) return;
            this.say('Загрузка…');
            try {
                const r = await fetch(this.url('restore', ''), { method: 'POST', headers: { 'Content-Type': 'text/plain' }, body: txt });
                const t = await r.text();
                if (!r.ok) throw new Error(t || r.status);
                this.say('Восстановлено ' + t + ' настроек, часы перезагружаются…');
                setTimeout(() => location.reload(), 9000);
            } catch (e) { this.say('Ошибка: ' + e.message, true); }
        };
        act.append(this.status, down, up, pick);
        wrap.append(r1, act);
        this.addChild(wrap);
    }
    // same auth parameter the web app adds to its own requests
    url(path, q) {
        let a = null;
        try { a = JSON.parse(localStorage.getItem('auth')); } catch (e) {}
        const parts = [q, a ? 'auth=' + (a >>> 0).toString(16) : ''].filter(Boolean);
        return '/' + path + (parts.length ? '?' + parts.join('&') : '');
    }
    say(t, err) { this.status.textContent = t; this.status.style.color = err ? '#e05050' : ''; }
    update(v) {}
    static css = ``;
}
class VfdTimer extends WidgetBase {
    constructor(data) {
        super(data);
        if (this.$row) this.$row.style.display = 'none';
        const mk = (tag, cls, txt) => {
            const e = document.createElement(tag);
            if (cls) e.className = cls;
            if (txt !== undefined) e.textContent = txt;
            return e;
        };
        this.mk = mk;
        const wrap = mk('div', 'vfdx');
        const pv = mk('div', 'vfdx_pv');
        this.cv = mk('canvas', 'vfdx_cv');
        this.cap = mk('div', 'vfdx_cap');
        pv.append(this.cv, this.cap);
        wrap.append(pv);
        this.seg = mk('div', 'vfdx_seg');
        this.modeBtns = ['Таймер', 'Секундомер', 'Помодоро'].map((t, i) => {
            const b = mk('button', 'vfdx_sbtn', t);
            b.onclick = () => { if (i !== this.st.mode) this.cmd('mode:' + i, { mode: i, state: 0 }); };
            this.seg.append(b);
            return b;
        });
        wrap.append(this.seg);
        // countdown length
        this.durRow = mk('div', 'vfdx_row');
        this.durRow.append(mk('span', 'vfdx_lbl', 'Длительность'));
        this.min = mk('input', 'vfdx_num'); this.min.type = 'number'; this.min.min = 0; this.min.max = 5999;
        this.sec = mk('input', 'vfdx_num'); this.sec.type = 'number'; this.sec.min = 0; this.sec.max = 59;
        const setDur = () => {
            const d = Math.max(1, (+this.min.value || 0) * 60 + (+this.sec.value || 0));
            this.cmd('dur:' + d, { dur: d, state: 0, ms: d * 1000 });
        };
        this.min.onchange = setDur; this.sec.onchange = setDur;
        this.durRow.append(this.min, mk('span', 'vfdx_lbl', 'мин'), this.sec, mk('span', 'vfdx_lbl', 'с'));
        const pre = mk('div', 'vfdx_seg');
        for (const m of [1, 3, 5, 10, 15, 30]) {
            const b = mk('button', 'vfdx_sbtn', m + ' мин');
            b.onclick = () => this.cmd('dur:' + m * 60, { dur: m * 60, state: 0, ms: m * 60000 });
            pre.append(b);
        }
        this.preRow = pre;
        // pomodoro lengths
        this.pomRow = mk('div', 'vfdx_row');
        const pn = (lbl, k) => {
            const n = mk('input', 'vfdx_num'); n.type = 'number'; n.min = 1; n.max = 99;
            n.onchange = () => {
                const v = Math.max(1, Math.min(99, Math.round(+n.value || 1)));
                this.st[k] = v;
                this.cmd('pomo:' + this.st.work + ',' + this.st.brk + ',' + this.st.lng, {});
            };
            this['p_' + k] = n;
            this.pomRow.append(mk('span', 'vfdx_lbl', lbl), n);
        };
        pn('Работа', 'work'); pn('перерыв', 'brk'); pn('длинный', 'lng');
        this.pomRow.append(mk('span', 'vfdx_lbl', 'мин'));
        wrap.append(this.durRow, this.preRow, this.pomRow);
        const act = mk('div', 'vfdx_act');
        this.status = mk('span', 'vfdx_st');
        this.bStart = mk('button', 'vfdx_btn vfdx_main', 'Старт');
        this.bStart.onclick = () => this.st.state === 1 ? this.cmd('pause', { state: 2 }) : this.cmd('start', { state: 1 });
        this.bSkip = mk('button', 'vfdx_btn', 'Пропустить');
        this.bSkip.onclick = () => this.cmd('skip', {});
        this.bReset = mk('button', 'vfdx_btn', 'Сброс');
        this.bReset.onclick = () => this.cmd('reset', { state: 0, round: 1, phase: 0 });
        act.append(this.status, this.bSkip, this.bReset, this.bStart);
        wrap.append(act);
        this.addChild(wrap);
        this.update(data.value);
        const tick = () => {
            if (!this.$root.isConnected) return;
            this.frame();
            requestAnimationFrame(tick);
        };
        setTimeout(tick, 0);
    }
    // the clock is the source of truth; the page only predicts between updates
    cmd(c, guess) {
        if ('ms' in guess || 'state' in guess) {
            this.st.ms = this.msNow();
            this.at = performance.now();
        }
        Object.assign(this.st, guess);
        if (guess.state === 0) this.st.ms = this.st.mode === 1 ? 0 : (this.st.mode === 0 ? this.st.dur * 1000 : this.st.work * 60000);
        this.sendValue(c);
        this.sync();
    }
    update(v) {
        const p = ((v ?? '') + '').split(',').map(Number);
        this.st = { mode: p[0] || 0, state: p[1] || 0, ms: p[2] || 0, dur: p[3] || 300, work: p[4] || 25, brk: p[5] || 5, lng: p[6] || 15, round: p[7] || 1, phase: p[8] || 0 };
        this.at = performance.now();
        this.sync();
    }
    msNow() {
        const d = this.st.state === 1 ? performance.now() - this.at : 0;
        return this.st.mode === 1 ? this.st.ms + d : Math.max(0, this.st.ms - d);
    }
    sync() {
        const s = this.st;
        this.modeBtns.forEach((b, i) => b.classList.toggle('vfdx_on', i === s.mode));
        this.durRow.style.display = this.preRow.style.display = s.mode === 0 ? '' : 'none';
        this.pomRow.style.display = s.mode === 2 ? '' : 'none';
        this.bSkip.style.display = s.mode === 2 && s.state ? '' : 'none';
        if (document.activeElement !== this.min) this.min.value = Math.floor(s.dur / 60);
        if (document.activeElement !== this.sec) this.sec.value = s.dur % 60;
        for (const k of ['work', 'brk', 'lng']) if (document.activeElement !== this['p_' + k]) this['p_' + k].value = s[k];
        this.bStart.textContent = s.state === 1 ? 'Пауза' : s.state === 2 ? 'Продолжить' : 'Старт';
        this.status.textContent = s.state === 1 ? 'Идёт, на часах' : s.state === 2 ? 'На паузе' : 'Остановлен';
    }
    // same text as timerDraw() in timer.cpp
    text() {
        const z = n => (n < 10 ? '0' : '') + n, s = this.st, ms = this.msNow();
        const hms = (v, centi) => {
            const t = Math.floor(v / 1000);
            if (t >= 3600) return Math.floor(t / 3600) + ':' + z(Math.floor(t / 60) % 60) + ':' + z(t % 60);
            return z(Math.floor(t / 60)) + ':' + z(t % 60) + (centi ? '.' + z(Math.floor(v / 10) % 100) : '');
        };
        let t = s.mode === 1 ? hms(ms, true) : hms(ms + 999, false);
        if (s.mode === 2) t = (s.phase ? 'П' : 'Р') + s.round + ' ' + t;
        if (s.state === 2 && Math.floor(performance.now() / 500) % 2) t = '';
        return ' '.repeat((8 - t.length) >> 1) + t;
    }
    frame() {
        window.vfdDraw(this.cv, window.vfdText(this.text()), 230);
        const s = this.st;
        this.cap.textContent = s.mode === 2 ? (s.phase ? 'Перерыв' : 'Работа') + ', раунд ' + s.round + ' · длинный перерыв после 4-го' :
            s.mode === 0 ? 'В конце часы мигают «ВРЕМЯ!»' : 'Секундомер';
    }
    static css = ``;
}
class VfdGlyphs extends WidgetBase {
    constructor(data) {
        super(data);
        if (this.$row) this.$row.style.display = 'none';
        const h = ((data.value ?? '') + '').padEnd(70, '0');
        this.g = [];
        for (let k = 0; k < 7; k++) {
            const cols = [];
            for (let c = 0; c < 5; c++) cols.push(parseInt(h.substr((k * 5 + c) * 2, 2), 16) & 0x7f);
            this.g.push(cols);
            window.vfdUser[k + 1] = cols;   // previews and the mirror draw from here
        }
        this.cur = 0;
        const mk = (tag, cls, txt) => {
            const e = document.createElement(tag);
            if (cls) e.className = cls;
            if (txt !== undefined) e.textContent = txt;
            return e;
        };
        const wrap = mk('div', 'vfdx');
        this.tiles = mk('div', 'vfdg_tiles');
        this.tileCv = [];
        for (let k = 0; k < 7; k++) {
            const b = mk('button', 'vfdg_tile');
            const c = mk('canvas'); c.width = 25; c.height = 35;
            b.append(c, mk('span', 'vfdg_num', '①②③④⑤⑥⑦'[k]));
            b.onclick = () => { this.cur = k; this.render(); };
            this.tiles.append(b);
            this.tileCv.push([b, c]);
        }
        const ed = mk('div', 'vfdg_ed');
        this.grid = mk('div', 'vfdg_grid');
        this.cells = [];
        for (let i = 0; i < 35; i++) { const d = mk('div'); d.dataset.i = i; this.grid.append(d); this.cells.push(d); }
        let painting = false, val = 0;
        const at = e => { const el = document.elementFromPoint(e.clientX, e.clientY); return el && el.parentNode === this.grid ? +el.dataset.i : -1; };
        const paint = i => {
            const x = i % 5, y = Math.floor(i / 5), g = this.g[this.cur];
            const nv = val ? g[x] | (1 << y) : g[x] & ~(1 << y);
            if (nv === g[x]) return;
            g[x] = nv; this.changed();
        };
        this.grid.addEventListener('pointerdown', e => {
            const i = at(e); if (i < 0) return;
            e.preventDefault();
            val = (this.g[this.cur][i % 5] >> Math.floor(i / 5)) & 1 ? 0 : 1;
            painting = true; paint(i);
        });
        this.grid.addEventListener('pointermove', e => { if (painting) { const i = at(e); if (i >= 0) paint(i); } });
        window.addEventListener('pointerup', () => painting = false);
        const side = mk('div', 'vfdg_side');
        const pre = {
            'Сердце': ['.....', '.#.#.', '#####', '#####', '.###.', '..#..', '.....'],
            'Смайл': ['.....', '.#.#.', '.#.#.', '.....', '#...#', '.###.', '.....'],
            'Нота': ['..###', '..#.#', '..#..', '..#..', '###..', '###..', '.....'],
            'Звезда': ['..#..', '..#..', '#####', '.###.', '.#.#.', '#...#', '.....'],
            'Капля': ['..#..', '..#..', '.###.', '#####', '#####', '.###.', '.....'],
            'Солнце': ['.....', '.#.#.', '#.#.#', '.###.', '#.#.#', '.#.#.', '.....'],
            'Котик': ['#...#', '#####', '#.#.#', '##.##', '#####', '.#.#.', '.....'],
            'Стрелка': ['..#..', '...#.', '#####', '...#.', '..#..', '.....', '.....'],
            'Колокол': ['..#..', '.###.', '.###.', '.###.', '#####', '..#..', '.....'],
            'Градусник': ['.#...', '.#.#.', '.#...', '.#.#.', '###..', '###..', '.###.'],
        };
        const chips = mk('div', 'vfdx_seg vfdg_pre');
        for (const n in pre) {
            const b = mk('button', 'vfdx_sbtn', n);
            b.onclick = () => {
                const rows = pre[n];
                for (let x = 0; x < 5; x++) this.g[this.cur][x] = rows.reduce((v, r, y) => v | (r[x] === '#' ? 1 << y : 0), 0);
                this.changed();
            };
            chips.append(b);
        }
        const tools = mk('div', 'vfdx_row');
        const tb = (t, fn) => { const b = mk('button', 'vfdx_btn', t); b.onclick = () => { fn(this.g[this.cur]); this.changed(); }; tools.append(b); };
        tb('Очистить', g => g.fill(0));
        tb('Инверсия', g => { for (let x = 0; x < 5; x++) g[x] = ~g[x] & 0x7f; });
        tb('Сдвиг ↑', g => { for (let x = 0; x < 5; x++) g[x] = g[x] >> 1; });
        tb('Сдвиг ↓', g => { for (let x = 0; x < 5; x++) g[x] = (g[x] << 1) & 0x7f; });
        side.append(mk('div', 'vfdx_lbl', 'Заготовки'), chips, tools);
        this.status = mk('div', 'vfdx_st', 'Сохраняется автоматически');
        side.append(this.status);
        ed.append(this.grid, side);
        wrap.append(this.tiles, ed);
        this.addChild(wrap);
        this.render();
    }
    hex() {
        return this.g.map(c => c.map(v => (v < 16 ? '0' : '') + v.toString(16)).join('')).join('');
    }
    changed() {
        this.render();
        this.status.textContent = 'Сохранение…';
        clearTimeout(this.saveT);
        this.saveT = setTimeout(() => { this.sendValue('S' + this.hex()); this.status.textContent = 'Сохранено ✓ и записано в дисплей'; }, 600);
    }
    render() {
        this.tileCv.forEach(([b, c], k) => {
            b.classList.toggle('vfdx_on', k === this.cur);
            const x = c.getContext('2d'), g = this.g[k];
            x.fillStyle = '#050c0b'; x.fillRect(0, 0, 25, 35);
            for (let col = 0; col < 5; col++) for (let row = 0; row < 7; row++) {
                x.fillStyle = (g[col] >> row) & 1 ? '#6ff7dc' : '#123430';
                x.fillRect(col * 5 + 1, row * 5 + 1, 3, 3);
            }
        });
        const g = this.g[this.cur];
        this.cells.forEach((d, i) => d.classList.toggle('vfdg_on', !!((g[i % 5] >> Math.floor(i / 5)) & 1)));
    }
    update(v) {}
    static css = `
.vfdg_tiles { display: flex; gap: 6px; flex-wrap: wrap; }
.vfdg_tile { border: 2px solid transparent; background: #0a1412; border-radius: 8px; padding: 5px 6px 2px; cursor: pointer; display: flex; flex-direction: column; align-items: center; gap: 2px; color: #9fd9cc; }
.vfdg_tile.vfdx_on { border-color: #3df5d0; }
.vfdg_num { font-size: 12px; }
.vfdg_ed { display: flex; gap: 14px; flex-wrap: wrap; align-items: flex-start; }
.vfdg_grid { display: grid; grid-template-columns: repeat(5, 30px); grid-template-rows: repeat(7, 30px); gap: 4px; padding: 8px; background: #050c0b; border-radius: 10px; touch-action: none; user-select: none; }
.vfdg_grid div { border-radius: 50%; background: #123430; cursor: pointer; }
.vfdg_grid div.vfdg_on { background: #6ff7dc; box-shadow: 0 0 8px #3df5d0; }
.vfdg_side { flex: 1; min-width: 180px; display: flex; flex-direction: column; gap: 8px; }
.vfdg_pre { flex-wrap: wrap; }
.vfdg_pre .vfdx_sbtn { flex: 0 0 auto; padding: 5px 8px; font-size: 13px; }
`;
}
)js";
