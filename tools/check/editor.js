/* Runs the script of web/editor.html without a browser, types into its hold time, position and tab name
 * fields and lets the loading of the layout fail, for the step "editor script" of tools/check.py:
 * node editor.js editor.html. Exit code 1 when something is wrong.
 *
 * The page is a stand-in with only what the script uses. A number field behaves as in a browser: text it
 * cannot parse gives an empty value and validity.badInput. How the page looks is not tested. */
"use strict";
const script = require("fs").readFileSync(process.argv[2], "utf8").match(/<script>([\s\S]*?)<\/script>/)[1];

class Element {
  constructor(tag) {
    const classes = new Set();
    Object.assign(this, { tag, kids: [], attributes: {}, listeners: {}, style: { setProperty() {} }, validity: { badInput: false }, typed: "" });
    this.classList = { toggle: (c, on) => on ? classes.add(c) : classes.delete(c), contains: c => classes.has(c) };
  }
  append(...kids) { this.kids.push(...kids); }
  addEventListener(name, f) { (this.listeners[name] ??= []).push(f); }
  setAttribute(key, value) { this.attributes[key] = value; }
  scrollIntoView() {}
  set textContent(v) { this.kids = v === "" ? [] : [v]; }
  get textContent() { return this.kids.map(k => typeof k === "string" ? k : k.textContent).join(""); }
  set value(v) {
    this.validity.badInput = this.attributes.type === "number" && !/^(-?\d*\.?\d+)?$/.test(v);
    this.typed = this.validity.badInput ? "" : String(v);
  }
  get value() { return this.typed; }
  type(v) { this.value = v; for (const name of ["input", "change"]) for (const f of this.listeners[name] || []) f({}); }
  all(want, found = []) {
    if (want(this)) found.push(this);
    for (const k of this.kids) if (k instanceof Element) k.all(want, found);
    return found;
  }
}

const ids = {}, wait = () => new Promise(done => setTimeout(done, 0));
let config, posted;
let failing = "down";     /* how api/config fails when it is read: "down", "500", "no JSON", or "" when it works.
                           * The first load of the page fails. */
let held = {};            /* a promise per "GET" or "POST": api/config does not answer before it is kept */
/* Holds the answer back until the returned function is called */
const hold = method => { let release; held[method] = new Promise(done => { release = done; }); return async () => { delete held[method]; release(); await wait(); await wait(); }; };
globalThis.document = { createElement: tag => new Element(tag), getElementById: id => ids[id] ??= new Element(id),
  documentElement: new Element("html"), body: new Element("body"),
  querySelector: s => ids.app.all(e => e.classList.contains(s.slice(1)))[0] || null };
globalThis.window = { scrollY: 0, scrollTo() {}, addEventListener() {} };
window.parent = window;
globalThis.setInterval = () => 0;
globalThis.fetch = async (url, options) => {
  await held[options ? "POST" : "GET"];
  if (options) { posted = JSON.parse(options.body); return { ok: true }; }
  if (!url.startsWith("api/config")) return { ok: true, json: async () => [] };
  if (failing === "down") throw new TypeError("Failed to fetch");
  if (failing === "500") return { ok: false, status: 500, json: async () => ({ error: "restarting" }) };
  return { ok: true, json: async () => { if (failing) throw new SyntaxError("Unexpected token <"); return structuredClone(config); } };
};

const problems = [];
const expect = (what, got, wanted) => {
  if (JSON.stringify(got) !== JSON.stringify(wanted)) problems.push(`${what}: got ${JSON.stringify(got)}, expected ${JSON.stringify(wanted)}`);
};
/* A click; a disabled button gets none */
const press = async id => { if (!ids[id].disabled) for (const f of ids[id].listeners.click) f({}); await wait(); await wait(); };
const open = async (language, hold) => {
  config = { language, tabs: ["A"], widgets: [{ tab: "A", type: "switch", entity: "switch.a", hold }, { tab: "A", type: "value", entity: "sensor.a", hold: "abc" }],
             footer: [{ entity: "switch.b", hold }] };
  await press("reload");
};
/* The fields of the switch widget and of the footer button */
const fields = () => ids.app.all(e => e.tag === "label" && /^(Hold time|Haltezeit)/.test(e.kids[0])).map(l => l.kids[1]);
/* The line below a field as the user sees it: empty while it is hidden */
const line = input => ids.app.all(e => e.kids.includes(input))[0].kids.filter(k => k.className === "attention-note" && !k.hidden).map(k => k.textContent).join("");
/* What a save makes of both fields: `saved` is the hold time in the layout, undefined when it has none;
 * `note` a part of the line below a marked field, undefined when it is not marked; `said` a part of the status */
const check = async (what, saved, note, said) => {
  const bad = note !== undefined;
  expect(`${what}, marked`, fields().map(i => i.classList.contains("attention")), [bad, bad]);
  expect(`${what}, line below`, fields().map(i => bad ? line(i).includes(note) : line(i) === ""), [true, true]);
  await press("save");
  expect(`${what}, saved`, [posted.widgets[0].hold, posted.footer[0].hold], [saved, saved]);
  expect(`${what}, reported`, [ids.msg.className, said instanceof RegExp ? said.test(ids.msg.textContent) : ids.msg.textContent.includes(said)], [bad ? "bad" : "", true]);
};

/* A layout that could not be loaded is shown as that, and nothing can be saved over the real one */
const refused = async what => {
  posted = undefined;
  expect(`${what}, error shown`, [ids.msg.className, /could not be loaded|konnte nicht geladen werden/.test(ids.msg.textContent)], ["bad", true]);
  expect(`${what}, save disabled`, ids.save.disabled, true);
  await press("save");
  expect(`${what}, nothing sent`, posted, undefined);
};
const loadFailures = async () => {
  await wait(); await wait();     /* the entity list arrives after the failed load: the error stays */
  await refused("first load fails");
  expect("first load fails, no layout shown", ids.app.all(e => e.tag === "input").length, 0);
  for (const how of ["down", "500", "no JSON", "{}", "null", "widgets no list"]) {
    failing = "";
    config = { language: "de", tabs: ["A"], widgets: [{ tab: "A", type: "value", entity: "sensor.a" }], footer: [] };
    await press("reload");
    expect(`before "${how}", loaded`, [ids.msg.className, !!ids.save.disabled], ["", false]);
    if (how === "{}") config = {};
    else if (how === "null") config = null;
    else if (how === "widgets no list") config = { language: "de", widgets: {} };
    else failing = how;
    await press("reload");
    await refused(`load fails, "${how}"`);
  }
  failing = "";
  config = { language: "de", tabs: ["A"], widgets: [{ tab: "A", type: "value", entity: "sensor.a" }], footer: [] };
  await press("reload");
  await press("save");
  expect("loaded after a failure, saved", posted && posted.widgets.length, 1);
};

/* While the layout is being loaded nothing can be saved: the answer replaces what is in the form */
const whileLoading = async () => {
  failing = "";
  config = { language: "en", tabs: ["A"], widgets: [{ tab: "A", type: "value", entity: "sensor.a" }], footer: [] };
  await press("reload");
  const blocked = async what => {
    posted = undefined;
    expect(`${what}, save disabled`, ids.save.disabled, true);
    await press("save");
    expect(`${what}, nothing sent`, posted, undefined);
  };
  let loaded = hold("GET");
  await press("reload");
  await blocked("loading");
  await loaded();
  expect("loaded, save enabled", !!ids.save.disabled, false);
  /* A save that ends while a load is under way */
  const saved = hold("POST");
  await press("save");
  loaded = hold("GET");
  await press("reload");
  await saved();
  await blocked("save ended while loading");
  await loaded();
  /* "Discard" twice: disabled until both loads have ended */
  const first = hold("GET");
  await press("reload");
  const second = hold("GET");
  await press("reload");
  await first();
  await blocked("one of two loads ended");
  await second();
  expect("both loads ended, save enabled", !!ids.save.disabled, false);
};

/* The source of a position is chosen on purpose: a change of the type to or from places takes the entity away */
const typeChange = async () => {
  const type = () => ids.app.all(e => e.tag === "select" && e.kids.some(k => k.attributes && k.attributes.value === "places"))[0];
  for (const [from, to, entity] of [["value", "places", undefined], ["places", "value", undefined], ["places", "gauge", undefined], ["value", "gauge", "sensor.a"]]) {
    config = { language: "en", tabs: ["A"], widgets: [{ tab: "A", type: from, entity: "sensor.a" }], footer: [] };
    await press("reload");
    type().type(to);
    const field = ids.app.all(e => e.tag === "input" && /^ent-/.test(e.attributes.list))[0];
    expect(`${from} to ${to}, field`, field.value, entity || "");
    posted = undefined;
    await press("save");
    expect(`${from} to ${to}, saved`, posted.widgets.map(w => w.entity), to === "places" ? [undefined] : entity ? [entity] : []);
  }
};

/* The position entity of a places widget comes through saving and loading */
const places = async () => {
  const position = () => ids.app.all(e => e.attributes.list === "ent-geo")[0];
  config = { language: "en", tabs: ["A"], widgets: [{ tab: "A", type: "places", entity: "device_tracker.mock" }], footer: [] };
  for (const what of ["loaded", "saved and loaded again"]) {
    await press("reload");
    expect(`places ${what}, field`, position().value, "device_tracker.mock");
    await press("save");
    expect(`places ${what}, saved`, posted.widgets[0].entity, "device_tracker.mock");
    config = posted;
  }
  position().type("zone.mock");
  await press("save");
  expect("places, other entity typed", posted.widgets[0].entity, "zone.mock");
  position().type("");
  await press("save");
  expect("places, field emptied", [posted.widgets.length, "entity" in posted.widgets[0]], [1, false]);
};

/* A tab name is not longer than the 31 bytes the app keeps, and is cut between characters */
const tabNames = async () => {
  const names = () => ids.app.all(e => e.attributes["aria-label"] === "Tab name");
  for (const [typed, kept] of [
    ["Übersicht Küche, Bad, Außenöfen und Büro", "Übersicht Küche, Bad, Außen"],     /* the ö would end at byte 32 */
    ["x".repeat(40), "x".repeat(31)],
    ["x".repeat(28) + "🚐", "x".repeat(28)],
    ["x".repeat(27) + "🚐", "x".repeat(27) + "🚐"]]) {
    config = { language: "en", tabs: ["A"], widgets: [{ tab: "A", type: "value", entity: "sensor.a" }], footer: [] };
    await press("reload");
    const field = names()[0];
    field.value = typed;
    for (const f of field.listeners.input || []) f({});
    /* A value set by the script while the field has focus keeps WebKit from firing "change" (T-0089) */
    expect(`tab "${typed}", not rewritten while typing`, field.value, typed);
    for (const f of field.listeners.change) f({});
    await press("save");
    expect(`tab "${typed}"`, [names()[0].value, posted.tabs, posted.widgets[0].tab], [kept, [kept], kept]);
  }
  /* Two names that the app would take for one: the second is not accepted */
  config = { language: "en", tabs: ["x".repeat(35), "B"], widgets: [], footer: [] };
  await press("reload");
  names()[1].type("x".repeat(31) + "yz");
  await press("save");
  expect("tab name taken by a longer one", posted.tabs, ["x".repeat(35), "B"]);
};

(async () => {
  (0, eval)(script);
  await loadFailures();
  await places();
  await tabNames();
  await whileLoading();
  await typeChange();
  for (const [language, ok, count, noNumber, without, outside, limited] of [
    ["en", "Saved. ", "1 widget, 1 button", "Not a number", "without the hold time", "Outside 0 to 5: saved as ", "nearest limit"],
    ["de", "Gespeichert. ", "1 Widget, 1 Taste", "Keine Zahl", "ohne die Haltezeit", "Außerhalb von 0 bis 5: wird als ", "nächsten Grenze"]]) {
    const reported = what => new RegExp(what + ".*: " + count + "\\.$");
    for (const [typed, saved] of [["1.5", 1.5], ["1,5", 1.5], [" 2 ", 2], ["0", 0], ["5", 5], ["", undefined]]) {
      await open(language, 3);
      for (const i of fields()) i.type(typed);
      await check(`${language}: "${typed}" typed`, saved, undefined, ok);
    }
    for (const typed of ["abc", "1,5 s", "-"]) {
      await open(language, 3);
      for (const i of fields()) i.type(typed);
      await check(`${language}: "${typed}" typed`, undefined, noNumber, reported(without));
    }
    for (const [typed, saved] of [["5,1", 5], ["99", 5], ["-1", 0], ["-0,5", 0]]) {
      await open(language, 3);
      for (const i of fields()) i.type(typed);
      await check(`${language}: "${typed}" typed`, saved, outside + saved, reported(limited));
    }
    /* What a layout may hold that the editor did not write */
    await open(language, "1.5");
    await check(`${language}: "1.5" as text in the layout`, 1.5, undefined, ok);
    await open(language, 9);
    await check(`${language}: 9 in the layout`, 5, outside + 5, reported(limited));
    /* The line follows what is typed */
    for (const i of fields()) i.type("x");
    await check(`${language}: then "x"`, undefined, noNumber, reported(without));
    for (const i of fields()) i.type("2");
    await check(`${language}: then "2"`, 2, undefined, ok);
  }
  /* Together with a missing entity: both are said, and a button that is not saved is not counted again */
  await open("en", "abc");
  const entity = ids.app.all(e => e.attributes.list === "ent-toggle")[1];
  expect("entity there, line below", line(entity), "");
  entity.type("");
  expect("entity missing, line below", line(entity), "Choose an entity, otherwise this button is not saved.");
  await press("save");
  expect("both", [posted.footer.length, ids.msg.textContent.match(/\d+ (widget|button)s?/g)], [0, ["1 button", "1 widget"]]);
  for (const p of problems) console.log(p);
  process.exit(problems.length ? 1 : 0);
})();
