// CIELO DIAGNOSTICO · Relay privado para Cloudflare Workers
// Recibe exclusivamente informes firmados por el ATOM; GitHub PAT NUNCA se almacena en el ATOM.
// Secrets obligatorios: DEVICE_SECRET y GITHUB_TOKEN
// Vars: GH_OWNER, GH_REPO, GH_BRANCH (opcional).
const te = new TextEncoder();
const MAX_BYTES = 30000;
const hex = bytes => [...bytes].map(b => b.toString(16).padStart(2, "0")).join("");
const safeEqual = (a, b) => {
  if (a.length !== b.length) return false;
  let mismatch = 0;
  for (let i = 0; i < a.length; i++) mismatch |= a.charCodeAt(i) ^ b.charCodeAt(i);
  return mismatch === 0;
};
const json = (value, status = 200) =>
  new Response(JSON.stringify(value), {
    status,
    headers: { "content-type": "application/json; charset=utf-8", "cache-control": "no-store" }
  });
function toBase64(input) {
  const bytes = te.encode(input);
  let result = "";
  for (let i=0; i<bytes.length; i+=8192) {
    result += String.fromCharCode(...bytes.subarray(i,i+8192));
  }
  return btoa(result);
}
async function ghRequest(env, path, init = {}) {
  const url = "https://api.github.com/repos/"+
    encodeURIComponent(env.GH_OWNER)+"/"+encodeURIComponent(env.GH_REPO)+path;
  return fetch(url, {
    ...init,
    headers: {
      "Authorization": "Bearer "+env.GITHUB_TOKEN,
      "Accept": "application/vnd.github+json",
      "X-GitHub-Api-Version": "2022-11-28",
      "User-Agent": "IWAGUMI-CIELO-Diagnostics-Relay",
      ...(init.headers || {})
    }
  });
}
async function upsert(env, filePath, content) {
  const branch = env.GH_BRANCH || "main";
  const encoded = filePath.split("/").map(encodeURIComponent).join("/");
  const route = "/contents/"+encoded;
  for (let attempt=0; attempt<3; attempt++) {
    let sha;
    const existing = await ghRequest(env, route+"?ref="+encodeURIComponent(branch));
    if (existing.status===200) sha=(await existing.json()).sha;
    else if (existing.status!==404) return {ok:false,status:existing.status};
    const payload = {
      message:"CIELO diagnostico: actualizar "+filePath,
      branch,
      content: toBase64(content),
      ...(sha?{sha}:{})
    };
    const r=await ghRequest(env,route,{
      method:"PUT",
      headers:{"Content-Type":"application/json"},
      body:JSON.stringify(payload)
    });
    if(r.ok) return {ok:true};
    if(r.status!==409 && r.status!==422) return {ok:false,status:r.status};
  }
  return {ok:false,status:409};
}
export default {
  async fetch(request, env) {
    const path = new URL(request.url).pathname;
    if(request.method==="GET" && path==="/health") return json({service:"cielo-diagnostico",ready:true});
    if(request.method!=="POST" || path!=="/ingest") return json({error:"not_found"},404);
    if(!env.DEVICE_SECRET || !env.GITHUB_TOKEN || !env.GH_OWNER || !env.GH_REPO)
      return json({error:"server_not_configured"},503);
    const contentLength=Number(request.headers.get("content-length")||0);
    if(contentLength>MAX_BYTES) return json({error:"report_too_large"},413);
    const stamp=request.headers.get("x-cielo-timestamp")||"";
    const sig=(request.headers.get("x-cielo-signature")||"").toLowerCase();
    const seconds=Number(stamp);
    if(!/^\d{10}$/.test(stamp)||!Number.isSafeInteger(seconds)||
       Math.abs(Date.now()/1000-seconds)>300||
       !/^[0-9a-f]{64}$/.test(sig))
      return json({error:"not_authorized"},401);
    const body=await request.text();
    if(te.encode(body).length>MAX_BYTES) return json({error:"report_too_large"},413);
    const key=await crypto.subtle.importKey("raw",te.encode(env.DEVICE_SECRET),
      {name:"HMAC",hash:"SHA-256"},false,["sign"]);
    const expected=hex(new Uint8Array(await crypto.subtle.sign("HMAC",key,te.encode(stamp+"."+body))));
    if(!safeEqual(expected,sig)) return json({error:"not_authorized"},401);
    let report;
    try{report=JSON.parse(body)}catch{return json({error:"invalid_json"},400)}
    if(report?.schema!=="iwagumi-cielo-diagnostico-v1" ||
       typeof report?.firmware!=="string" ||
       !/^\d+\.\d+\.\d+$/.test(report.firmware) ||
       typeof report?.uptime_sec!=="number" ||
       !Array.isArray(report?.events) ||
       report.events.length>140)
      return json({error:"report_schema_invalid"},400);
    // Extra defensive: secret values and private network credentials never archived.
    const serialized=JSON.stringify(report);
    if(/"homePass"|"otaPinHash"|"DEVICE_SECRET"|"GITHUB_TOKEN"/i.test(serialized))
      return json({error:"sensitive_field"},400);
    const archive=JSON.stringify(report,null,2)+"\n";
    const first=await upsert(env,"diagnosticos/ultimo.json",archive);
    if(!first.ok) return json({error:"private_archive_unavailable"},502);
    // Copia diaria compacta para comparar tendencias de los últimos 7 días.
    // La última muestra nocturna reemplaza a la anterior del mismo día.
    let dailySaved=false;
    const now=new Date();
    if(now.getUTCHours()>=21){
      const day=now.toISOString().slice(0,10);
      const daily=await upsert(env,"diagnosticos/dias/"+day+".json",archive);
      dailySaved=daily.ok;
    }
    return json({saved:true,dailySaved,location:"private_github",version:report.firmware});
  }
};
