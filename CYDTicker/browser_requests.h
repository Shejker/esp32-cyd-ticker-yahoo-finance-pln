#pragma once
#include <Arduino.h>
static const char REQUEST_SCRIPT[] PROGMEM = R"JS(
<script>
async function requestJson(url,options){
 const deadline=Date.now()+90000;
 const signal=options&&options.signal;
 async function get(target,opts){
  const controller=new AbortController(),abort=function(){controller.abort();};
  if(signal&&signal.aborted)abort();
  if(signal)signal.addEventListener('abort',abort,{once:true});
  const timer=setTimeout(abort,15000);
  try{
   const response=await fetch(target,Object.assign({cache:'no-store'},opts,{signal:controller.signal}));
   if(!response.headers.get('content-type')?.includes('application/json'))throw new Error('The device did not return JSON (HTTP '+response.status+').');
   const data=await response.json();return {response:response,data:data};
  }catch(error){
   if(controller.signal.aborted&&!signal?.aborted)throw new Error('Device request timed out.');
   throw error;
  }finally{clearTimeout(timer);if(signal)signal.removeEventListener('abort',abort);}
 }
 let result=await get(url,options);
 if(url.startsWith('/api/portfolio-position?')||url.startsWith('/api/histprice?')){
  for(let retry=0;retry<5&&result.response.status===503&&result.data.error?.includes('worker is busy');retry++){
   await new Promise(function(resolve){setTimeout(resolve,3000);});
   result=await get(url,options);
  }
 }
 let job=result.response.status===202?result.data.job:null;
 let delay=500,pollRetried=false;
 while(job&&result.response.status===202){
  if(Date.now()>deadline)throw new Error('History request timed out. Retry when the device is available.');
  await new Promise(function(resolve){setTimeout(resolve,delay);});
  try{result=await get('/api/history-job?id='+encodeURIComponent(job));pollRetried=false;}
  catch(error){if(signal?.aborted||pollRetried)throw error;pollRetried=true;}
  delay=Math.min(2000,delay+250);
 }
 return result;
}
function transactionRequestId(){const bytes=new Uint8Array(16);crypto.getRandomValues(bytes);return Array.from(bytes,function(b){return b.toString(16).padStart(2,'0');}).join('');}
</script>
)JS";
