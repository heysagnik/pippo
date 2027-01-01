import { Globe } from './globe';
import { Live } from './live';
import { Lock } from './lock';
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

        <Card span="md:col-span-4" title="Learns from your fixes" text="Correct a small spelling and pippo learns to write it your way.">
          <Timeline />
        </Card>

        <Card span="md:col-span-4" title="Free and open source" text="No account and no subscription. Read the code, or build it yourself.">
          <Source />
        </Card>
      </div>
    </section>
  );
}
