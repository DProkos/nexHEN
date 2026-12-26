const fs = require('fs'), vm = require('vm'), assert = require('assert');
const source = fs.readFileSync(process.argv[2], 'utf8');
const marker = '// BEGIN NEXHEN NAV UNLOAD OPTIONS';
assert(source.includes(marker));
const script = source.slice(source.indexOf(marker));
const native = Object.fromEntries(['View','Button','Text','Modal','FocusLayerPS'].map(n => [n, function Native(){}]));
const slots = [], effects = [], timers = [], logs = [], finishers = [];
let cursor = 0;
const element = (type, props, ...children) => ({type, props: Object.assign({}, props,
  children.length ? {children: children.length === 1 ? children[0] : children} : {}),
  ref: props && props.ref, key: props && props.key});
const React = {
  Component: function Component(props) {this.props=props;},
  Fragment: Symbol('Fragment'), createElement: element,
  cloneElement: (e,p) => Object.assign({}, e, {ref: p.ref || e.ref, props: Object.assign({}, e.props,p)}),
  useState(initial) {
    const i = cursor++;
    if (!(i in slots)) slots[i] = initial;
    return [slots[i], v => { slots[i] = typeof v === 'function' ? v(slots[i]) : v; }];
  },
  useRef(initial) { const i=cursor++; if (!(i in slots)) slots[i]={current:initial}; return slots[i]; },
  useEffect(fn,deps) {
    const i=cursor++, previous=slots[i];
    if (!previous || deps.some((v,j) => v !== previous.deps[j])) {
      if (previous && previous.cleanup) previous.cleanup();
      const state={deps}; slots[i]=state; effects.push(() => {state.cleanup=fn();});
    }
  }
};
const platformFonts={SizeSmall:27,SizeXSmall:24};
const NX = {finishElements:f => finishers.push(f), react:() => React,
  access:() => ({kind:'webpack',require:id => id===5 ? {FontSizePS:platformFonts} : native}), log:(a,b) => logs.push([a,b])};
const context = {__nexhen:NX, setTimeout:fn => {timers.push(fn);return fn;},
  clearTimeout:fn => {const i=timers.indexOf(fn);if(i!==-1)timers.splice(i,1);}};
vm.createContext(context);vm.runInContext(script,context);vm.runInContext(script,context);
assert.strictEqual(finishers.length,1);
const finish=finishers[0], uri='/system_ex/vsh_asset/nexHENic.png';
let crosses=0, propagated=0, restored=0, triggerRestored=0, legacyRef=null, legacyTriggerRef=null;
const press=() => crosses++;
// The real wrapper drops arbitrary outer props and passes a string icon to Button.
function nav(p) {return element(native.View,{style:{width:56},ref:node => {legacyRef=node;},
  children:element(native.Button,{icon:p.iconId,onPress:p.onPress})});}
const original=nav({iconId:uri,onPress:press,onOptionsKeyDown:() => {throw Error('dropped prop');}});
original.props.children.ref=node => {legacyTriggerRef=node;};
const mounted=finish(native.View,original.props,original);
assert.notStrictEqual(mounted,original);
function render() {cursor=0;const tree=mounted.type(mounted.props);while(effects.length)effects.shift()();return tree;}
function flush() {let count=0;while(timers.length){assert(++count<20);timers.shift()();}}
function nodes(root,predicate) {
  if(!root)return [];
  if(Array.isArray(root))return root.flatMap(n => nodes(n,predicate));
  if(typeof root!=='object')return [];
  return (predicate(root)?[root]:[]).concat(nodes(root.props && root.props.children,predicate));
}
const byId=(tree,id) => nodes(tree,n => n.props && n.props.testID===id)[0];
const modal=tree => byId(tree,'nexhen-options-dropdown');
function open(tree) {tree.props.children[0].props.onOptionsKeyDown({stopPropagation(){propagated++;}});return render();}
let tree=render(), view=tree.props.children[0];
assert.strictEqual(view.props.style,original.props.style);
assert.strictEqual(view.props.children.props.onPress,original.props.children.props.onPress);
view.props.children.props.onPress();assert.strictEqual(crosses,1);
const anchor={focus(){restored++;},measureInWindow(cb){cb(1300,50,56,56);}};
view.props.ref(anchor);assert.strictEqual(legacyRef,anchor);
const trigger={focus(){triggerRestored++;}};
view.props.children.props.ref(trigger);assert.strictEqual(legacyTriggerRef,trigger);
assert(!modal(tree));assert(!logs.some(l => l[1].startsWith('action ')));
tree=open(tree);assert(modal(tree));assert.strictEqual(crosses,1);assert.strictEqual(propagated,1);
const layer=nodes(tree,n => n.type===native.FocusLayerPS)[0];
assert.strictEqual(layer.props.style.left,1068);assert.strictEqual(layer.props.style.top,130);
assert.strictEqual(nodes(tree,n => n.type===native.Button).length,1); // icon only
assert.strictEqual(byId(tree,'nexhen-action-unload_hen').type,native.View);
assert.strictEqual(typeof modal(tree).props.animationType,'object');
assert.strictEqual(modal(tree).props.animationType.show.type,'linear');
assert.strictEqual(modal(tree).props.animationType.hide.duration,0);
assert.strictEqual(byId(tree,'nexhen-dropdown-panel').props.style.width,520);
for(const text of nodes(tree,n => n.type===native.Text))
  assert(Object.values(platformFonts).includes(text.props.style.fontSize),'Every text must use FontSizePS');
byId(tree,'nexhen-action-unload_hen').props.onPress();tree=render();
const cancel=byId(tree,'nexhen-action-cancel'), confirm=byId(tree,'nexhen-action-confirm');
assert(cancel && confirm);
for(const text of nodes(tree,n => n.type===native.Text))
  assert(Object.values(platformFonts).includes(text.props.style.fontSize),'Confirmation fonts must use FontSizePS');
assert.strictEqual(cancel.props.style.borderColor,'#eeeeee');
assert(!logs.some(l => l[1].startsWith('action ')));
cancel.props.onPress();tree=render();assert(byId(tree,'nexhen-action-unload_hen'));
assert(!byId(tree,'nexhen-action-confirm'));assert(!logs.some(l => l[1].startsWith('action ')));
modal(tree).props.onRequestClose();tree=render();flush();assert(!modal(tree));assert(triggerRestored>0);assert.strictEqual(restored,0);
assert(!logs.some(l => l[1].startsWith('action ')));
// Reopen and confirm twice through a stale event: transport request emitted once.
tree=open(tree);byId(tree,'nexhen-action-unload_hen').props.onPress();tree=render();
const confirmOnce=byId(tree,'nexhen-action-confirm').props.onPress;
confirmOnce();confirmOnce();tree=render();assert(!modal(tree));
assert.strictEqual(logs.filter(l => l[1]==='action unload_hen confirmed').length,1);
// Contributors add a row without changing the controller or component.
let extra=0;
assert(NX.henMenu.registerAction({id:'status',title:'Status',onSelect(){extra++;}}));
assert(!NX.henMenu.registerAction({id:'status',title:'Duplicate',onSelect(){extra++;}}));
assert(!NX.henMenu.registerAction({id:'bad id',title:'Invalid',onSelect(){extra++;}}));
assert(!NX.henMenu.registerAction({id:'unsafe',title:'Missing handler'}));
const copy=NX.henMenu.actions();copy.pop();assert.strictEqual(NX.henMenu.actions().length,2);
tree=open(tree);byId(tree,'nexhen-action-status').props.onPress();tree=render();assert.strictEqual(extra,1);
assert(!modal(tree));assert.strictEqual(logs.filter(l => l[1]==='action unload_hen confirmed').length,1);
// Ancestor/unrelated/existing-handler isolation; object icon compatibility.
const other=nav({iconId:'/other.png',onPress:press});assert.strictEqual(finish(native.View,other.props,other),other);
const ancestor=element(native.View,{children:[mounted,other]});assert.strictEqual(finish(native.View,ancestor.props,ancestor),ancestor);
assert.strictEqual(finish(mounted.type,mounted.props,mounted),mounted);
const custom=nav({iconId:uri,onPress:press});custom.props.onOptionsKeyDown=press;
assert.strictEqual(finish(native.View,custom.props,custom),custom);
const objectIcon=nav({iconId:{uri},onPress:press});assert.notStrictEqual(finish(native.View,objectIcon.props,objectIcon),objectIcon);
const missing=nav({iconId:uri});assert.strictEqual(finish(native.View,missing.props,missing),missing);
// Simulate a child renderer error: it is contained, recorded, and not retried.
tree=open(tree);
const boundaryNode=nodes(tree,n => n.type && n.type.nexhenPopupBoundary)[0];
assert(boundaryNode);
const boundary=new boundaryNode.type(boundaryNode.props);
boundary.state=boundaryNode.type.getDerivedStateFromError(new Error('simulated native child failure'));
assert.strictEqual(boundary.render(),null);
boundary.componentDidCatch(new Error('simulated native child failure'),{componentStack:'Modal > Row'});
tree=render();assert(!modal(tree));
tree=open(tree);assert(!modal(tree));
assert(logs.some(l => l[1].startsWith('dropdown render failed:')));
assert(logs.some(l => l[1].includes('disabled after render failure')));
assert.strictEqual(logs.filter(l => l[1]==='action unload_hen confirmed').length,1);
const absent=native.Modal;native.Modal=null;assert.strictEqual(finish(native.View,original.props,original),original);native.Modal=absent;
const empty={};vm.createContext(empty);vm.runInContext(script,empty);
console.log('PASS: scoped native View binding; compact modal; measured anchor; Cross/ref preservation; Cancel-first confirmation; Back dismissal; duplicate-confirm suppression; RNPS Modal animation contract; FontSizePS-only text; actual HEN trigger ref restoration; focusable text rows; contained renderer failure; extensible action registration; ancestor and missing-runtime isolation');
