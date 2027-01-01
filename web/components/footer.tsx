const link = 'flex min-h-11 items-center text-ink/70 hover:text-ink hover:underline md:min-h-9';

export function Footer({ repo }: { repo: string }) {
  const columns: [string, [string, string][]][] = [
    ['Product', [['Download for Windows', '/download'], ['Releases', `${repo}/releases`]]],
    ['Source', [['GitHub', repo], ['Report an issue', `${repo}/issues`], ['MIT License', `${repo}/blob/main/LICENSE`], ['Privacy policy', '/privacy']]],
    ['Credits', [['TinyASR speech models', 'https://huggingface.co/TelegramMessenger/TinyASR'], ['Smart Tidy model', 'https://huggingface.co/heysagnik/smart-tidy'], ['Third-party notices', `${repo}/blob/main/THIRD_PARTY_NOTICES.md`]]],
  ];

  return (
    <footer className="overflow-hidden border-t border-ink/10 px-5 pt-16">
      <div className="mx-auto max-w-[1160px]">
        <div className="grid grid-cols-2 gap-x-6 gap-y-10 text-sm md:grid-cols-[2fr_1fr_1fr_1fr]">
          <div className="col-span-2 md:col-span-1">
            <a href="/" aria-label="pippo home" className="inline-flex min-h-11 items-center gap-2">
              <img src="/assets/pippo.svg" alt="" width={36} height={36} />
              <img src="/assets/wordmark-light.svg" alt="" width={58} height={24} />
            </a>
            <p className="mt-3 max-w-[30ch] text-base leading-6 text-muted">Voice typing that stays on your computer. Windows now, macOS and Linux coming.</p>
            <a href="/download" data-event="download_click" data-from="footer" className="btn-solid mt-6 inline-flex min-h-11 items-center px-5 font-medium">Download</a>
          </div>
          {columns.map(([title, links]) => (
            <nav key={title} aria-label={title}>
              <h2 className="mb-2 font-semibold">{title}</h2>
              <ul>
                {links.map(([label, href]) => (
                  <li key={label}><a href={href} data-event="footer_link_click" data-from={label} className={link}>{label}</a></li>
                ))}
              </ul>
            </nav>
          ))}
        </div>

        <div className="mt-14 flex flex-wrap justify-between gap-2 border-t border-ink/10 py-6 text-sm text-muted">
          <p>© 2027 Sagnik Sahoo</p>
          <p>App names and logos belong to their owners.</p>
        </div>

        <img src="/assets/wordmark-light.svg" alt="" className="-mb-[5%] w-full opacity-[.06] select-none" />
      </div>
    </footer>
  );
}
