// Serve read-only game files on a project subpath. No live website, login or port required.
const {test,expect}=require('@playwright/test');
const path=require('node:path');
const fs=require('node:fs');
const root=path.resolve(__dirname,'../../docs');
const results=path.resolve(__dirname,'../../captures/local/site');
const base='https://preview.test/dead-current/';
const problems=new WeakMap();
function serve(){
test.beforeEach(async ({page})=>{
  const errors=[];
  problems.set(page,errors);
  page.on('pageerror',e=>errors.push(e.message));
  page.on('console',m=>{
    if(m.type()==='error' || /GL_INVALID_|WebGL: INVALID_/.test(m.text())) errors.push(m.text());
  });
  await page.route('**/*',async route=>{
    const url=route.request().url();
    if(url.startsWith('file:')) {
      const file=require('node:url').fileURLToPath(url);
      if(file.startsWith(root+path.sep)||file===path.resolve(__dirname,'../../build/web/offline.js')) return route.continue();
    }
    if(!url.startsWith(base)) {errors.push('Unexpected URL '+url);return route.abort();}
    const name=path.resolve(root,decodeURIComponent(url.slice(base.length).split('?')[0]));
    if(!name.startsWith(root+path.sep) || !fs.existsSync(name)) {
      errors.push('Missing '+name);
      return route.fulfill({status:404,body:''});
    }
    const contentType={'.wasm':'application/wasm','.vtt':'text/vtt','.mp4':'video/mp4','.wav':'audio/wav',
      '.woff2':'font/woff2','.webp':'image/webp','.mp3':'audio/mpeg'}[path.extname(name)];
    // Chromium exposes only the played interval as seekable when a media
    // range request receives 200. Match Pages' byte serving for chapter jumps.
    const range=route.request().headers().range?.match(/^bytes=(\d+)-(\d*)$/);
    if(range&&contentType==='video/mp4'){
      const size=fs.statSync(name).size, start=Number(range[1]);
      const end=range[2]?Math.min(size-1,Number(range[2])):size-1;
      if(start>end)return route.fulfill({status:416,headers:{'content-range':'bytes */'+size}});
      return route.fulfill({status:206,contentType,body:fs.readFileSync(name).subarray(start,end+1),
        headers:{'accept-ranges':'bytes','content-range':'bytes '+start+'-'+end+'/'+size}});
    }
    return route.fulfill({path:name,contentType});
  });
});
test.afterEach(({page})=>{expect(problems.get(page)).toEqual([]);});
}
async function shot(page,name){
  await page.evaluate(()=>document.fonts.ready);
  await page.screenshot({path:path.join(results,name+'.png'),animations:'disabled'});
}

module.exports={test,expect,path,fs,root,results,base,serve,shot};
