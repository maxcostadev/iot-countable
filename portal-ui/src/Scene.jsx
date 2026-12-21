// Ilustração do cabo, do prototype.html.
export function Scene() {
  return (
      <svg viewBox="0 0 800 300" preserveAspectRatio="xMidYMax slice" aria-hidden="true">
      <circle cx="520" cy="92" r="30" fill="var(--sun)"/>
      <path d="M0 206Q110 130 230 196T470 178T800 190V300H0z" fill="var(--far)"/>
      <path d="M0 226Q90 172 200 206Q300 258 420 250T620 222Q710 190 800 214V300H0z" fill="var(--mid)"/>
      <path d="M0 262Q140 226 260 268T540 276T800 252V300H0z" fill="var(--near)"/>
      <path d="M236 222V142M264 226V142M230 142h40M236 180l28 24M264 180l-28 24M536 242V172M564 242V172M530 172h40M536 200l28 22M564 200l-28 22" stroke="var(--cable)" stroke-width="4" fill="none" stroke-linecap="round"/>
      <path d="M250 152Q400 206 550 182" stroke="var(--cable)" stroke-width="2.500" fill="none"/>
      <g id="chair"><path d="M0 0V16M-18 34L0 16L18 34" stroke="var(--cable)" stroke-width="2.500" fill="none"/><path d="M-20 34h40v7h-40z" fill="var(--cable)"/><path d="M-17 24a7 7 0 0 1 14 0zM3 24a7 7 0 0 1 14 0z" fill="#f26a1b"/><path d="M-15 25h10v10h-10zM5 25h10v10H5z" fill="var(--sky2)"/></g></svg>
  )
}
