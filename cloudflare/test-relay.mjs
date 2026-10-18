import assert from "node:assert/strict";
import { webcrypto } from "node:crypto";
import relay from "./cielo-diagnostico-worker.mjs";
if (!globalThis.crypto) globalThis.crypto=webcrypto;
const env = {
  DEVICE_SECRET:"cielo-ejemplo-clave-solo-para-pruebas-2026",
  GITHUB_TOKEN:"token-simulado-solo-test",
  GH_OWNER:"rmw9mw9s49-blip",GH_REPO:"iwagumi-cielo",GH_BRANCH:"main"
};
const seen=[];
globalThis.fetch=async (url,opts={})=>{
  seen.push({url:String(url),method:opts.method||"GET"});
  if((opts.method||"GET")==="GET")return new Response(JSON.stringify({message:"Not Found"}),{status:404});
  const body=JSON.parse(opts.body);
  assert(body.message.includes("diagnostico"));
  assert(!String(opts.body).includes(env.DEVICE_SECRET));
  assert(opts.headers.Authorization==="Bearer "+env.GITHUB_TOKEN);
  return new Response(JSON.stringify({content:{sha:"abcd"}}),{status:201});
};
const report={schema:"iwagumi-cielo-diagnostico-v1",firmware:"9.5.0",
  uptime_sec:120,events:["MINUTO | prueba del ATOM"],system:{watchdog_active:true}};
const content=JSON.stringify(report),ts=String(Math.floor(Date.now()/1000));
const key=await crypto.subtle.importKey("raw",new TextEncoder().encode(env.DEVICE_SECRET),
  {name:"HMAC",hash:"SHA-256"},false,["sign"]);
const sig=[...new Uint8Array(await crypto.subtle.sign("HMAC",key,
  new TextEncoder().encode(ts+"."+content)))].map(b=>b.toString(16).padStart(2,"0")).join("");
function send(signature=sig,body=content){
 return relay.fetch(new Request("https://cielo.example.workers.dev/ingest",{
  method:"POST",headers:{"x-cielo-timestamp":ts,"x-cielo-signature":signature},
  body
 }),env);
}
const ok=await send();assert.equal(ok.status,200,await ok.text());
const result=await ok.json();assert.equal(result.saved,true);
assert(seen.some(x=>x.url.includes("/diagnosticos%2Fultimo.json")||
                        x.url.includes("/diagnosticos/ultimo.json")));
const invalid=await send("0".repeat(64));assert.equal(invalid.status,401);
const bad=await send(sig,JSON.stringify({...report,firmware:"INVALID"}));
assert.equal(bad.status,401,"Contenido alterado sin refirmar debe rechazarse");
const missingEnv=await relay.fetch(new Request("https://x.workers.dev/ingest",{
 method:"POST",headers:{"x-cielo-timestamp":ts,"x-cielo-signature":sig},body:content
}),{...env,GITHUB_TOKEN:""});
assert.equal(missingEnv.status,503);
const alive=await relay.fetch(new Request("https://x.workers.dev/health"),env);
assert.equal(alive.status,200);
console.log("CIELO relay: HMAC válido, rechazo de alteraciones, ausencia de token y archivado privado comprobados");
