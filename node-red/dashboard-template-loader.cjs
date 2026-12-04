// Test adapter for the ACTUAL ui-template parser bundled in installed Dashboard.
// A general Vue SFC compiler is insufficient: Dashboard evaluates each property
// separately and recognizes a smaller lifecycle/API surface.
const fs=require('fs'),path=require('path'),os=require('os'),vm=require('vm');
const {createRequire}=require('module');
function parseDashboardTemplate(script, globals={}) {
    const pkg=path.join(os.homedir(),'.node-red/node_modules/@flowfuse/node-red-dashboard/package.json');
    const req=createRequire(pkg);
    const assets=path.join(path.dirname(pkg),'dist/assets');
    let source='';
    for(const file of fs.readdirSync(assets).filter(f=>/^index-.*\.js$/.test(f))) {
        const text=fs.readFileSync(path.join(assets,file),'utf8');
        const begin=text.indexOf('function processProperty('),end=text.indexOf('const VueParser=');
        if(begin>=0&&end>begin){source=text.slice(begin,end);break;}
    }
    if(!source)throw Error('Installed Dashboard parser changed; review the adapter.');
    const parse=vm.runInNewContext(source+';parseSFC',{
        parse$2:req('acorn').parse,escodegen:req('escodegen'),console,
        requestAnimationFrame(){return 1},cancelAnimationFrame(){},
        setInterval(){return 1},clearInterval(){},...globals
    });
    return parse(script);
}
module.exports={parseDashboardTemplate};
