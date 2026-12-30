import { Globe } from './globe';
import { Live } from './live';
import { Pill } from './wave';

const APPS: [string, string][] = [
  ['slack', 'Slack'], ['gmail', 'Gmail'], ['vscode', 'Visual Studio Code'], ['notion', 'Notion'], ['github', 'GitHub'], ['teams', 'Microsoft Teams'],
  ['outlook', 'Outlook'], ['figma', 'Figma'], ['linear', 'Linear'], ['word', 'Word'], ['chrome', 'Chrome'], ['whatsapp', 'WhatsApp'],
  ['discord', 'Discord'], ['telegram', 'Telegram'], ['zoom', 'Zoom'], ['obsidian', 'Obsidian'], ['calendar', 'Google Calendar'], ['powershell', 'PowerShell'],
];

function Card({ span, title, text, children }: { span: string; title: string; text: string; children: React.ReactNode }) {
  return (
    <Live className={`flex min-w-0 flex-col bg-white p-7 md:p-10 ${span}`}>
      <h3 className="text-2xl font-medium tracking-tight">{title}</h3>
      <p className="mt-2 max-w-[42ch] text-base leading-6 text-muted">{text}</p>
      <div className="mt-auto pt-8">{children}</div>
    </Live>
  );
}

const sheet = 'sheet rounded-xl bg-white text-sm';

function Keyboard() {
  return (
    <div role="img" aria-label="Holding the left Alt key: the spoken sentence is typed">
      <div aria-hidden="true">
        <div className={`${sheet} mb-6 flex items-center justify-between gap-3 p-4`}>
          <p><span className="say">Running ten minutes late.</span></p>
          <Pill moving />
        </div>
        <div className="flex gap-2">
          <span className="key flex-[1.5]">Shift</span>
          {['Z', 'X', 'C', 'V', 'B'].map((k) => <span key={k} className="key flex-1">{k}</span>)}
        </div>
        <div className="mt-2 flex gap-2">
          <span className="key flex-[1.2]">Ctrl</span>
          <span className="key flex-1">Win</span>
          <span className="alt flex-[1.3] rounded-[11px] bg-[linear-gradient(135deg,#1a4be0,#8fb0ff,#1a4be0)] p-[3px]">
            <span className="grid h-full place-items-end rounded-lg bg-white p-2 text-sm font-medium text-accent">Alt</span>
          </span>
          <span className="key flex-[4]" />
        </div>
      </div>
    </div>
  );
}

// The wave from pippo's icon, pressed into the lock.
const MARK = 'M309.0 451.0C333.1 451.0 330.5 479.0 352.0 479.0C377.0 479.0 374.0 315.0 402.0 315.0C432.8 315.0 429.5 493.0 457.0 493.0C484.5 493.0 481.2 421.0 512.0 421.0C542.2 421.0 539.0 505.0 566.0 505.0C592.0 505.0 588.9 369.0 618.0 369.0C646.0 369.0 643.0 473.0 668.0 473.0C690.5 473.0 687.8 445.0 713.0 445.0C734.0 445.0 751.0 463.8 751.0 487.0C751.0 510.2 734.0 529.0 713.0 529.0C687.8 529.0 690.5 507.0 668.0 507.0C643.0 507.0 646.0 593.0 618.0 593.0C588.9 593.0 592.0 541.0 566.0 541.0C539.0 541.0 542.2 709.0 512.0 709.0C481.2 709.0 484.5 529.0 457.0 529.0C429.5 529.0 432.8 599.0 402.0 599.0C374.0 599.0 377.0 513.0 352.0 513.0C330.5 513.0 333.1 533.0 309.0 533.0C289.1 533.0 273.0 514.6 273.0 492.0C273.0 469.4 289.1 451.0 309.0 451.0Z';

function Lock() {
  const shackle = 'M70 150V72a40 40 0 0 1 80 0v46';
  return (
    <svg aria-hidden="true" viewBox="0 0 220 250" className="h-36 w-auto drop-shadow-[0_18px_18px_rgb(17_17_17/.28)]" fill="none">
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

const SOURCE = "pub fn UiWave.hear(mut w: UiWave, power: f32, samples: u64) {\n    w.power += power\n    w.samples += samples\n    if w.samples < HUD_SLICE {\n        return\n    }\n    let db = 10.0 * std.f32.log10(std.num.max<f32>(w.power / w.samples.to_f32(), 0.0000000001))\n    w.loudest = std.num.max<f32>(std.num.max<f32>(db, w.loudest - HUD_FORGET_DB), HUD_QUIET_DB)\n    let part = ui.clamp01(1.0 + (db - w.loudest) / HUD_RANGE_DB)\n    w.levels[w.count % HUD_KEPT] = part * part * part\n    w.count += 1\n    w.power = 0.0\n    w.samples = 0\n}\n\n/// Scrolls on by `seconds`, faster when far behind.\npub fn UiWave.advance(mut w: UiWave, seconds: f32) {\n    let heard = w.count.to_f32()\n    let pace = std.num.max<f32>(1.0 + 0.5 * (heard - w.head - HUD_BEHIND), 0.0)\n    w.head = std.num.min<f32>(w.head + pace * seconds / HUD_SLICE_SECONDS, heard)\n}\n\n/// How loud a voice sounds, from its RMS: -50 dBFS and below is 0, -10 dBFS and above is 1.\npub fn ui_loudness(rms: f32) -> f32 {\n    let db = 20.0 * std.f32.log10(std.num.max<f32>(rms, 0.00001))\n    std.num.min<f32>(std.num.max<f32>((db + 50.0) / 40.0, 0.0), 1.0)\n}\n\n/// Eases `current` towards `target` over `seconds`: quick to rise, slow to fall.\npub fn ui_follow(current: f32, target: f32, seconds: f32) -> f32 {\n    let time_constant: f32 = if target > current { 0.05 } else { 0.28 }\n    let step = std.num.min<f32>(seconds / (time_constant + seconds), 1.0)\n    current + (target - current) * step\n}";

function Megabytes() {
  return (
    <div role="img" aria-label="Out of 100 megabytes, the app takes 4 and one speech model about 40">
      <div aria-hidden="true" className="grid grid-cols-20 gap-1">
        {Array.from({ length: 100 }, (_, i) => (
          <span key={i} style={{ animationDelay: `${i * 14}ms` }} className={`aspect-square rounded-[3px] ${i < 4 ? 'cell bg-ink' : i < 44 ? 'cell bg-accent' : 'bg-ink/8'}`} />
        ))}
      </div>
      <p aria-hidden="true" className="mt-5 flex flex-wrap gap-x-5 gap-y-1 text-sm text-muted">
        <span className="flex items-center gap-2"><i className="size-2.5 rounded-[3px] bg-ink" />App, 4 MB</span>
        <span className="flex items-center gap-2"><i className="size-2.5 rounded-[3px] bg-accent" />Model, 40 MB</span>
      </p>
    </div>
  );
}

const STEPS = [['You fix it', 'Sagnick', 'Sagnik'], ['You fix it again', 'Sagnick', 'Sagnik'], ['pippo writes it', '', 'Sagnik']];

function Timeline() {
  return (
    <ol className="relative before:absolute before:top-3 before:bottom-3 before:left-[11px] before:w-px before:bg-ink/15">
      {STEPS.map(([label, wrong, right], i) => (
        <li key={label} style={{ animationDelay: `${i * 0.7}s` }} className="step relative flex items-center gap-4 py-3">
          <span aria-hidden="true" className={`grid size-6 shrink-0 place-items-center rounded-full text-xs ${wrong ? 'bg-white shadow-[0_0_0_1px_rgb(17_17_17/.15)]' : 'bg-accent text-white'}`}>{wrong ? i + 1 : <svg viewBox="0 0 12 12" className="size-3" fill="none" stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round"><path d="m2 6.5 2.5 2.5L10 3.5" /></svg>}</span>
          <span className="flex-1 text-sm text-muted">{label}</span>
          <span className="text-lg">
            {wrong && <s className="mr-2 text-muted">{wrong}</s>}
            <span className={wrong ? '' : 'font-semibold text-accent'}>{right}</span>
          </span>
        </li>
      ))}
    </ol>
  );
}

function Source() {
  return (
    <div role="img" aria-label="The open source logo, filled with pippo's own source code" className="flex justify-center">
      <div aria-hidden="true" className="keyhole relative size-52 overflow-hidden bg-[#3da639]">
        <pre className="scroll-code absolute top-0 left-3 font-mono text-[7px] leading-[10px] text-white/80">{SOURCE}{'\n'}{SOURCE}</pre>
      </div>
    </div>
  );
}

export function Bento() {
  return (
    <section id="features" aria-labelledby="features-title" className="mx-auto max-w-[1200px] scroll-mt-24 px-5 py-20 md:py-28">
      <h2 id="features-title" className="mb-12 max-w-[12ch] text-5xl leading-[1.02] tracking-[-0.04em] md:text-7xl">Less typing, same apps</h2>

      <div className="grid grid-cols-1 gap-px overflow-hidden rounded-2xl border border-ink/10 bg-ink/10 md:grid-cols-12">
        <Card span="md:col-span-7" title="Hold Alt and talk" text="Keep the left Alt key down while you speak. Let go and the text is typed.">
          <Keyboard />
        </Card>

        <Live className="flex min-w-0 flex-col items-center justify-center bg-white p-7 text-center md:col-span-5 md:p-10">
          <Lock />
          <h3 className="mt-8 text-2xl font-medium tracking-tight">Everything stays local</h3>
          <p className="mt-2 max-w-[34ch] text-base leading-6 text-muted">Your voice becomes text on your own computer and is never uploaded.</p>
        </Live>

        <Card span="md:col-span-6" title="73 languages, no switching" text="pippo picks up which one you are speaking from those you have installed.">
          <Globe />
        </Card>

        <Card span="md:col-span-6" title="Works in any app" text="If there is a cursor in it, your words can land there.">
          <div aria-label="Some apps pippo types into" role="group" className="-mx-7 flex h-[360px] flex-col justify-center gap-4 overflow-hidden [mask-image:linear-gradient(90deg,#0000,#000_12%,#000_88%,#0000)] md:-mx-10">
            {[APPS.slice(0, 9), APPS.slice(9)].map((row, r) => (
              <div key={r} className={`marquee flex w-max motion-reduce:w-full ${r ? 'marquee-back' : ''}`}>
                {[false, true].map((copy) => (
                  <ul key={String(copy)} aria-hidden={copy} className={`flex gap-4 py-2 pr-4 motion-reduce:flex-wrap motion-reduce:justify-center ${copy ? 'motion-reduce:hidden' : ''}`}>
                    {row.map(([file, name]) => (
                      <li key={file} className={`${sheet} grid size-20 shrink-0 place-items-center`}>
                        <img src={`/assets/apps/${file}.svg`} alt={name} title={name} className="size-9 object-contain" />
                      </li>
                    ))}
                  </ul>
                ))}
              </div>
            ))}
          </div>
        </Card>

        <Card span="md:col-span-4" title="Small and fast" text="The app is about 4 MB and loads one speech model of about 40 MB at a time, so it suits low-end PCs.">
          <Megabytes />
        </Card>

        <Card span="md:col-span-4" title="Learns from your fixes" text="Correct the same small spelling twice and pippo writes it your way.">
          <Timeline />
        </Card>

        <Card span="md:col-span-4" title="Free and open source" text="No account and no subscription. Read the code, or build it yourself.">
          <Source />
        </Card>
      </div>
    </section>
  );
}
