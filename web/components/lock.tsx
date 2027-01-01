// The wave from pippo's icon, pressed into the lock.
const MARK = 'M226.2 518.4C226.2 479.8 253.2 447.6 288 447.6C331.8 447.6 338.2 486.3 383.3 486.3C434.8 486.3 432.2 331.8 488.8 331.8C548 331.8 550.6 499.1 608.6 499.1C660.1 499.1 666.5 434.8 718 434.8C761.8 434.8 797.8 492.7 797.8 563.5C797.8 634.3 761.8 692.3 718 692.3C666.5 692.3 660.1 576.4 608.6 576.4C550.6 576.4 548 670.4 488.8 670.4C432.2 670.4 434.8 563.5 383.3 563.5C338.2 563.5 331.8 589.3 288 589.3C253.2 589.3 226.2 557.1 226.2 518.4Z';

export function Lock({ className = 'h-36' }: { className?: string }) {
  const shackle = 'M70 150V72a40 40 0 0 1 80 0v46';
  return (
    <svg aria-hidden="true" viewBox="0 0 220 250" className={`${className} w-auto drop-shadow-[0_18px_18px_rgb(17_17_17/.28)]`} fill="none">
      <defs>
        <linearGradient id="metal" gradientUnits="userSpaceOnUse" x1="60" x2="160">
          <stop stopColor="#2c2f39" /><stop offset=".22" stopColor="#8a90a2" /><stop offset=".45" stopColor="#3d414d" /><stop offset=".8" stopColor="#5d6272" /><stop offset="1" stopColor="#23252d" />
        </linearGradient>
        <linearGradient id="body" x1="0" y1="0" x2="1" y2="1">
          <stop stopColor="#3a3d47" /><stop offset=".5" stopColor="#282a32" /><stop offset="1" stopColor="#1c1d23" />
        </linearGradient>
        <linearGradient id="edge" x1="0" y1="0" x2="0" y2="1">
          <stop stopColor="#fff" stopOpacity=".28" /><stop offset=".25" stopColor="#fff" stopOpacity=".04" /><stop offset="1" stopColor="#000" stopOpacity=".5" />
        </linearGradient>
      </defs>
      <g className="shackle">
        <path d={shackle} stroke="url(#metal)" strokeWidth="21" />
        <path d={shackle} stroke="#fff" strokeOpacity=".16" strokeWidth="3" transform="translate(-4 -2)" />
      </g>
      <g className="body">
        <rect x="34" y="108" width="152" height="134" rx="26" fill="url(#body)" />
        <rect x="35" y="109" width="150" height="132" rx="25" stroke="url(#edge)" strokeWidth="2" />
        <g transform="translate(34 100) scale(.149)">
          <path d={MARK} fill="#fff" fillOpacity=".12" transform="translate(0 12)" />
          <path d={MARK} fill="#121318" />
        </g>
      </g>
    </svg>
  );
}
