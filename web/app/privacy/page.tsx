import type { Metadata } from 'next';
import { REPO } from '../site';

export const metadata: Metadata = {
  title: 'Privacy policy | pippo',
  description: 'What pippo, voice typing for Windows, reads, stores and sends.',
  alternates: { canonical: '/privacy' },
};

const sections: { title: string; text?: string; items?: string[] }[] = [
  {
    title: 'In short',
    text: 'Your speech is turned into text on your own computer. The pippo app has no account, no advertising and no analytics, and it does not send your audio, your text or your keystrokes to us or to anyone else.',
  },
  {
    title: 'Microphone',
    items: [
      'pippo records while you dictate. The audio is processed on your computer and then discarded, unless you turn on keeping recordings with your history (off by default).',
      'The microphone also runs while pippo shows its level in the settings window, and between dictations if you turn on the option to keep it ready (off by default). What it hears then is not kept.',
    ],
  },
  {
    title: 'Keyboard and mouse',
    items: [
      'To notice your shortcuts, pippo uses a Windows keyboard and mouse hook while it runs, so every key press and click passes through it. Keys are compared with your shortcuts and used to tell whether you typed between two dictations. They are not saved as a log and not sent anywhere.',
      'Learn from my corrections is on by default. For up to 30 seconds after pippo pastes a dictation, it follows what you type in that window to see how you correct the text. After a click, and when it stops following, it may ask Windows accessibility features for the text around the cursor in that control. It does not follow or read password fields that Windows identifies as such.',
      'From this it keeps only small spelling fixes: the word or short phrase as pippo heard it and as you wrote it. A clear spelling fix is added to your vocabulary the first time; any other is kept as a number (a hash) and added the second time. You can turn this off, and remove or forget learned words, on the Vocabulary page.',
    ],
  },
  {
    title: 'Clipboard and other apps',
    items: [
      'pippo pastes through the clipboard, keeping what was there in memory and putting it back afterwards when it can. It asks Windows to leave dictated text out of clipboard history and cloud sync.',
      'It reads the name of the app you dictate into, to paste correctly and to label your history.',
    ],
  },
  {
    title: 'What is stored on your computer',
    items: [
      'Settings, including your shortcuts and chosen microphone.',
      'History: dictated text, the app it went into, its language and the time. Kept for one week by default. You can choose a day, a month, forever or not at all, delete single entries or clear it.',
      'Recordings, only if you turned them on. They are deleted with their history entries.',
      'Your vocabulary and what was learned from corrections, the downloaded speech models, and a small file used to restore other apps’ volume.',
      'These files are not encrypted by pippo. Anyone or any program with access to your Windows account can read them.',
      'They are kept in %LOCALAPPDATA%\\pippo; delete that folder to remove them. The settings window can open it.',
    ],
  },
  {
    title: 'When pippo goes online',
    items: [
      'Speech models are downloaded from Hugging Face (huggingface.co) when you set up pippo or choose to download a language. The optional Cohere and Parakeet models come from Hugging Face, and the programs that run them from GitHub.',
      'pippo asks GitHub for a newer version after it starts and about once a day, and downloads an update from GitHub when you ask it to.',
      'As with any download, Hugging Face and GitHub receive your IP address and ordinary request details, under their own privacy policies. No audio, text or identifier from pippo is included.',
    ],
  },
  {
    title: 'Your choices',
    text: 'You can pause listening or quit from the tray icon, turn off learning, history and recordings, block microphone access in Windows Settings, and delete the files or uninstall at any time. We hold no copy of your data, so there is nothing for us to access, correct or delete.',
  },
  {
    title: 'This website',
    items: [
      'This site sets no cookies. It uses diy-analytics to count visits and see which buttons are used.',
      'It records the pages you view, the site that sent you, campaign tags in the address, your browser, operating system and device type, clicks on download and GitHub links, page speed, and errors on the page with the steps that led to them.',
      'It keeps a random visitor ID in your browser’s local storage, and a session ID until you close the tab. Clearing this site’s data removes them.',
      'The analytics server and the company hosting this site receive your IP address and ordinary request details, and may log them.',
    ],
  },
];

export default function Privacy() {
  return (
    <main className="mx-auto max-w-[68ch] px-5 py-16">
      <a href="/" className="text-muted underline">pippo</a>
      <h1 className="mt-6 text-4xl font-semibold tracking-tight">Privacy policy</h1>
      <p className="mt-2 text-muted">For pippo, voice typing for Windows, by Sagnik Sahoo. Last updated 2 January 2027.</p>

      {sections.map(({ title, text, items }) => (
        <section key={title} className="mt-10">
          <h2 className="mb-3 text-xl font-semibold">{title}</h2>
          {text && <p>{text}</p>}
          {items && (
            <ul className="list-disc space-y-2 pl-5">
              {items.map(item => <li key={item}>{item}</li>)}
            </ul>
          )}
        </section>
      ))}

      <section className="mt-10">
        <h2 className="mb-3 text-xl font-semibold">Changes and contact</h2>
        <p>
          Changes to this policy appear on this page. pippo is open source, so you can check all of the above in the{' '}
          <a href={REPO} className="underline">code</a>. For questions, open an{' '}
          <a href={`${REPO}/issues`} className="underline">issue on GitHub</a>. Issues are public, so leave out private details.
        </p>
      </section>
    </main>
  );
}