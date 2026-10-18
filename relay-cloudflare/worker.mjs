// CIELO 9.5 - relay seguro para Cloudflare Workers.
// Despliegue: copiar en Worker, y configurar DOS secrets:
//   GH_DIAGNOSTIC_TOKEN = Fine-grained PAT Contents Read/Write solo repo privado iwagumi-cielo
//   CIELO_DEVICE_TOKEN  = secreto aleatorio 32-120 caracteres, copiado también al ATOM.
// Nunca insertar esos secrets aquí en texto. No habilita control remoto de luces.
// El ATOM solo envía texto diagnóstico; el relay solo escribe UN archivo maestro privado.
const OWNER="rmw9mw9s49-blip";
const REPO="iwagumi-cielo";
const DEST="diagnostico/INFORME_MAESTRO_ACTUAL.txt";
const REF="main";
function reply(text,status=200){
 return new Response(text,{status,headers:{"Content-Type":"text/plain; charset=utf-8","Cache-Control":"no-store"}});
}
async function sameSecret(provided,expected){
 if(typeof provided!=="string"||typeof expected!=="string"||
    provided.length<32||expected.length<32||provided.length>120)return false;
 const enc=new TextEncoder();
 const [a,b]=await Promise.all([crypto.subtle.digest("SHA-256",enc.encode(provided)),
                                crypto.subtle.digest("SHA-256",enc.encode(expected))]);
 const aa=new Uint8Array(a),bb=new Uint8Array(b);
 let diff=0;
 for(let i=0;i<aa.length;i++)diff|=aa[i]^bb[i];
 return diff===0;
}
function b64UTF8(input){
 const bytes=new TextEncoder().encode(input);
 let binary="";
 for(let i=0;i<bytes.length;i+=8192)
   binary+=String.fromCharCode(...bytes.subarray(i,i+8192));
 return btoa(binary);
}
async function github(env,path,init={}){
 const url="https://api.github.com/repos/"+OWNER+"/"+REPO+"/contents/"+path+"?ref="+REF;
 return fetch(url,{
  ...init,
  headers:{
   "Authorization":"Bearer "+env.GH_DIAGNOSTIC_TOKEN,
   "Accept":"application/vnd.github+json",
   "X-GitHub-Api-Version":"2022-11-28",
   "User-Agent":"Iwagumi-Cielo-Private-Diagnostics-Relay",
   ...(init.headers||{})
  }
 });
}
export default {
 async fetch(request,env){
  const url=new URL(request.url);
  if(url.pathname==="/health"&&request.method==="GET")
    return reply("CIELO relay online; el diagnostico privado no es publico");
  if(url.pathname!=="/ingest"||request.method!=="POST")return reply("Not found",404);
  if(!env.GH_DIAGNOSTIC_TOKEN||!env.CIELO_DEVICE_TOKEN)
    return reply("Relay secrets not configured",503);
  if(!await sameSecret(request.headers.get("X-Cielo-Token"),
                       env.CIELO_DEVICE_TOKEN))
    return reply("Unauthorized",401);
  if(request.headers.get("X-Cielo-Schema")!=="cielo-master-v1")
    return reply("Unsupported schema",422);
  const declared=Number(request.headers.get("content-length")||0);
  if(declared>45000)return reply("Report too large",413);
  const body=await request.text();
  if(body.length<100||body.length>45000||
    !body.startsWith("IWAGUMI CIELO 9.5 - INFORME MAESTRO UNICO\n"))
    return reply("Report format invalid",422);
  const previous=await github(env,DEST);
  let sha;
  if(previous.status===200){const data=await previous.json();sha=data.sha;}
  else if(previous.status!==404)return reply("GitHub read error "+previous.status,502);
  const content=b64UTF8(body);
  const commit={message:"CIELO: actualizar informe maestro privado ("+
    new Date().toISOString().slice(0,16)+"Z)",content,branch:REF};
  if(sha)commit.sha=sha;
  const put=await github(env,DEST,{
    method:"PUT",
    headers:{"Content-Type":"application/json"},
    body:JSON.stringify(commit)
  });
  if(!put.ok)return reply("GitHub write error "+put.status,502);
  return reply("INFORME_MAESTRO_ACTUAL.txt actualizado en repo privado",200);
 }
};
