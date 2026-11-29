import{L as h,a as l,b as s,c as e,d as a,j as d,k as c}from"./c-NWVSXYWI.js";import"./c-6ZDK5XPD.js";var u=()=>{var n,t;let i=window.navigator.userAgent,o=((t=(n=window.navigator)===null||n===void 0?void 0:n.userAgentData)===null||t===void 0?void 0:t.platform)||window.navigator.platform,m=["macOS","Macintosh","MacIntel","MacPPC","Mac68K"],p=["Win32","Win64","Windows","WinCE"],g=["iPhone","iPad","iPod"];return m.indexOf(o)!==-1?"Mac OS":g.indexOf(o)!==-1?"iOS":p.indexOf(o)!==-1?"Windows":/Android/.test(i)?"Android":/Linux/.test(o)?"Linux":null};var w=a`
  <svg
    version="1.1"
    id="Capa_1"
    xmlns="http://www.w3.org/2000/svg"
    xmlns:xlink="http://www.w3.org/1999/xlink"
    x="0px"
    y="0px"
    viewBox="0 0 510.322 510.322"
    xml:space="preserve"
    style="width: 28px; vertical-align: middle;"
  >
    <g>
      <path
        style="fill:currentColor;"
        d="M429.064,159.505c0-0.151,0.086-1.057,0.086-1.057c0-75.282-61.261-136.521-136.543-136.521    c-52.244,0-97.867,30.587-120.753,76.339c-11.67-9.081-25.108-15.682-40.273-15.682c-37.166,0-67.387,30.199-67.387,67.387    c0,0,0.453,3.279,0.798,5.824C27.05,168.716,0,203.423,0,244.516c0,25.389,9.901,49.268,27.848,67.171    c17.968,17.99,41.804,27.869,67.193,27.869h130.244v46.83h-54.66l97.694,102.008l95.602-102.008h-54.66v-46.83H419.25    c50.174,0,91.072-40.855,91.072-90.986C510.3,201.827,474.428,164.639,429.064,159.505z M419.207,312.744H309.26v-55.545h-83.975    v55.545H95.019c-18.184,0-35.333-7.075-48.211-19.996c-12.878-12.878-19.953-30.005-19.953-48.189    c0-32.68,23.21-60.808,55.264-66.956l12.511-2.394l-2.092-14.431l-1.488-10.785c0-22.347,18.184-40.51,40.531-40.51    c13.266,0,25.691,6.514,33.305,17.408l15.229,21.873l8.52-25.303c15.013-44.652,56.796-74.656,103.906-74.656    c60.506,0,109.709,49.203,109.709,109.644l-1.337,25.712l15.121,0.302l3.149-0.086c35.419,0,64.216,28.797,64.216,64.216    C483.401,283.969,454.604,312.744,419.207,312.744z"
      />
    </g>
  </svg>
`,r=class extends d{render(){let t=u(),i=t==="Android";return document.documentElement.lang==="de"?this._renderDe(t,i):e`
      <ew-dialog open @closed=${this._handleClose}>
        <div slot="headline">No port selected</div>
        <div slot="content">
          <div>
            If you didn't select a port because you didn't see your device
            listed, try the following steps:
          </div>
          <ol>
            ${i?e`
                    <li>
                      Make sure that the device is plugged into this phone or
                      tablet. Most phones need a USB OTG adapter or a USB-C
                      cable to connect to a device.
                    </li>
                  `:e`
                    <li>
                      Make sure that the device is connected to this computer
                      (the one that runs the browser that shows this website)
                    </li>
                  `}
            <li>
              Most devices have a tiny light when it is powered on. If yours has
              one, make sure it is on.
            </li>
            <li>
              Make sure that the USB cable you use can be used for data and is
              not a power-only cable.
            </li>
            ${t==="Linux"?e`
                    <li>
                      If you are using a Linux flavor, make sure that your user
                      is part of the <code>dialout</code> group so it has
                      permission to access the device.
                      <code class="block"
                        >sudo usermod -a -G dialout YourUserName</code
                      >
                      You may need to log out & back in or reboot to activate
                      the new group access.
                    </li>
                  `:""}
            ${i?e`
                    <li>
                      No drivers are needed on Android. If your device still
                      isn't listed, its USB chip may not be supported on Android
                      yet. Try again from a computer instead.
                    </li>
                  `:e`
                    <li>
                      Make sure you have the right drivers installed. Below are
                      the drivers for common chips used in ESP devices:
                      <ul>
                        <li>
                          CP2102 drivers:
                          <a
                            href="https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers"
                            target="_blank"
                            rel="noopener"
                            >Windows & Mac</a
                          >
                        </li>
                        <li>
                          CH342, CH343, CH9102 drivers:
                          <a
                            href="https://www.wch.cn/downloads/CH343SER_ZIP.html"
                            target="_blank"
                            rel="noopener"
                            >Windows</a
                          >,
                          <a
                            href="https://www.wch.cn/downloads/CH34XSER_MAC_ZIP.html"
                            target="_blank"
                            rel="noopener"
                            >Mac</a
                          >
                          <br />
                          (download via blue button with ${w} icon)
                        </li>
                        <li>
                          CH340, CH341 drivers:
                          <a
                            href="https://www.wch.cn/downloads/CH341SER_ZIP.html"
                            target="_blank"
                            rel="noopener"
                            >Windows</a
                          >,
                          <a
                            href="https://www.wch.cn/downloads/CH341SER_MAC_ZIP.html"
                            target="_blank"
                            rel="noopener"
                            >Mac</a
                          >
                          <br />
                          (download via blue button with ${w} icon)
                        </li>
                      </ul>
                    </li>
                  `}
          </ol>
        </div>
        <div slot="actions">
          ${this.doTryAgain?e`
                  <ew-text-button @click=${this.close}>Cancel</ew-text-button>
                  <ew-text-button @click=${this.tryAgain}>
                    Try Again
                  </ew-text-button>
                `:e`
                  <ew-text-button @click=${this.close}>Close</ew-text-button>
                `}
        </div>
      </ew-dialog>
    `}_renderDe(t,i){return e`
      <ew-dialog open @closed=${this._handleClose}>
        <div slot="headline">Kein Anschluss gewählt</div>
        <div slot="content">
          <div>Wenn das Gerät nicht in der Liste stand, helfen diese Schritte:</div>
          <ol>
            ${i?e`<li>Das Gerät muss an diesem Handy oder Tablet angeschlossen sein. Die meisten Handys
                  brauchen dafür einen USB-OTG-Adapter oder ein USB-C-Kabel.</li>`:e`<li>Das Gerät muss an diesem Computer angeschlossen sein (dem, auf dem der Browser mit
                  dieser Seite läuft).</li>`}
            <li>Viele Geräte haben eine kleine Betriebs-LED. Falls vorhanden: Leuchtet sie?</li>
            <li>Das USB-Kabel muss Daten übertragen können – reine Ladekabel funktionieren nicht.</li>
            <li>Beim ESP32-S3-Stick: <b>BOOT</b> gedrückt halten, einstecken, <b>BOOT</b> loslassen und
              noch einmal versuchen.</li>
            ${t==="Linux"?e`<li>Unter Linux muss der Benutzer in der Gruppe <code>dialout</code> sein, damit er auf
                  das Gerät zugreifen darf.
                  <code class="block">sudo usermod -a -G dialout DeinBenutzername</code>
                  Danach ab- und wieder anmelden oder neu starten.</li>`:""}
            ${i?e`<li>Unter Android sind keine Treiber nötig. Erscheint das Gerät trotzdem nicht, wird sein
                  USB-Chip unter Android vielleicht nicht unterstützt – dann an einem Computer versuchen.</li>`:e`<li>Die ESP32-S3- und ESP32-C6-Boards brauchen keinen Treiber (USB direkt im Chip). Andere
                  ESP-Boards mit USB-Seriell-Wandler brauchen eventuell einen:
                  <ul>
                    <li>CP2102: <a href="https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers"
                      target="_blank" rel="noopener">Windows & Mac</a></li>
                    <li>CH342, CH343, CH9102: <a href="https://www.wch.cn/downloads/CH343SER_ZIP.html"
                      target="_blank" rel="noopener">Windows</a>,
                      <a href="https://www.wch.cn/downloads/CH34XSER_MAC_ZIP.html" target="_blank"
                      rel="noopener">Mac</a></li>
                    <li>CH340, CH341: <a href="https://www.wch.cn/downloads/CH341SER_ZIP.html"
                      target="_blank" rel="noopener">Windows</a>,
                      <a href="https://www.wch.cn/downloads/CH341SER_MAC_ZIP.html" target="_blank"
                      rel="noopener">Mac</a></li>
                  </ul></li>`}
          </ol>
        </div>
        <div slot="actions">
          ${this.doTryAgain?e`<ew-text-button @click=${this.close}>Abbrechen</ew-text-button>
                <ew-text-button @click=${this.tryAgain}>Erneut versuchen</ew-text-button>`:e`<ew-text-button @click=${this.close}>Schließen</ew-text-button>`}
        </div>
      </ew-dialog>
    `}tryAgain(){var t;this.close(),(t=this.doTryAgain)===null||t===void 0||t.call(this)}close(){this.shadowRoot.querySelector("ew-dialog").close()}async _handleClose(){this.parentNode.removeChild(this)}};r.styles=[h,s`
      li + li,
      li > ul {
        margin-top: 8px;
      }
      ul,
      ol {
        margin-bottom: 0;
        padding-left: 1.5em;
      }
      li code.block {
        display: block;
        margin: 0.5em 0;
      }
    `];r=l([c("ewt-no-port-picked-dialog")],r);var A=async n=>{let t=document.createElement("ewt-no-port-picked-dialog");return t.doTryAgain=n,document.body.append(t),!0};export{A as openNoPortPickedDialog};
