import"./c-6ZDK5XPD.js";var a=()=>"usb"in navigator&&(!("serial"in navigator)||/Android/.test(navigator.userAgent)),l=()=>"serial"in navigator||"usb"in navigator,s,d=()=>s??(s=import("./c-YRWNVKXO.js")),c=()=>{a()&&d().catch(()=>{s=void 0})},u=async()=>{if(!a())return navigator.serial.requestPort();let{requestUsbSerialPort:e}=await d();return e()};var i=async e=>{import("./c-ZPX2A5DD.js");let o;try{o=await u()}catch(t){if(t.name==="NotFoundError"){import("./c-RSCDSQE7.js").then(p=>p.openNoPortPickedDialog(()=>i(e)));return}alert(`Error: ${t.message}`);return}if(!o)return;try{await o.open({baudRate:115200,bufferSize:8192})}catch(t){alert(t.message);return}let r=document.createElement("ewt-install-dialog");r.port=o,r.manifestPath=e.manifest||e.getAttribute("manifest"),r.overrides=e.overrides,r.addEventListener("closed",()=>{o.close()},{once:!0}),document.body.appendChild(r)};var n=class e extends HTMLElement{connectedCallback(){if(this.renderRoot)return;if(this.renderRoot=this.attachShadow({mode:"open"}),!e.isSupported||!e.isAllowed){this.toggleAttribute("install-unsupported",!0),this.renderRoot.innerHTML=e.isAllowed?"<slot name='unsupported'>Your browser does not support installing things on ESP devices. Use Mozilla Firefox, Google Chrome, Microsoft Edge or Google Chrome on Android.</slot>":"<slot name='not-allowed'>You can only install ESP devices on HTTPS websites or on the localhost.</slot>";return}this.toggleAttribute("install-supported",!0),c();let o=document.createElement("slot");o.addEventListener("click",async t=>{t.preventDefault(),i(this)}),o.name="activate";let r=document.createElement("button");if(r.innerText="Connect",o.append(r),"adoptedStyleSheets"in Document.prototype&&"replaceSync"in CSSStyleSheet.prototype){let t=new CSSStyleSheet;t.replaceSync(e.style),this.renderRoot.adoptedStyleSheets=[t]}else{let t=document.createElement("style");t.innerText=e.style,this.renderRoot.append(t)}this.renderRoot.append(o)}};n.isSupported=l();n.isAllowed=window.isSecureContext;n.style=`
  button {
    position: relative;
    cursor: pointer;
    font-size: 14px;
    font-weight: 500;
    padding: 10px 24px;
    color: var(--esp-tools-button-text-color, #fff);
    background-color: var(--esp-tools-button-color, #03a9f4);
    border: none;
    border-radius: var(--esp-tools-button-border-radius, 9999px);
  }
  button::before {
    content: " ";
    position: absolute;
    top: 0;
    bottom: 0;
    left: 0;
    right: 0;
    opacity: 0.2;
    border-radius: var(--esp-tools-button-border-radius, 9999px);
  }
  button:hover::before {
    background-color: rgba(255,255,255,.8);
  }
  button:focus {
    outline: none;
  }
  button:focus::before {
    background-color: white;
  }
  button:active::before {
    background-color: grey;
  }
  :host([active]) button {
    color: rgba(0, 0, 0, 0.38);
    background-color: rgba(0, 0, 0, 0.12);
    box-shadow: none;
    cursor: unset;
    pointer-events: none;
  }
  .hidden {
    display: none;
  }`;customElements.define("esp-web-install-button",n);export{n as InstallButton};
