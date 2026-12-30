/* Runs the script of web/editor.html without a browser and types into its hold time fields, for the step
 * "editor script" of tools/check.py: node editor.js editor.html. Exit code 1 when something is wrong.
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
globalThis.document = { createElement: tag => new Element(tag), getElementById: id => ids[id] ??= new Element(id),
  documentElement: new Element("html"), body: new Element("body"),
  querySelector: s => ids.app.all(e => e.classList.contains(s.slice(1)))[0] || null };
globalThis.window = { scrollY: 0, scrollTo() {}, addEventListener() {} };
window.parent = window;
globalThis.setInterval = () => 0;
globalThis.fetch = async (url, options) => {
  if (options) { posted = JSON.parse(options.body); return { ok: true }; }
  return { json: async () => url.startsWith("api/config") ? structuredClone(config) : [] };
};

const problems = [];
const expect = (what, got, wanted) => {
  if (JSON.stringify(got) !== JSON.stringify(wanted)) problems.push(`${what}: got ${JSON.stringify(got)}, expected ${JSON.stringify(wanted)}`);
};
const press = async id => { for (const f of ids[id].listeners.click) f({}); await wait(); await wait(); };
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

(async () => {
  (0, eval)(script);
  await wait();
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
