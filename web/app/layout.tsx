import type { Metadata, Viewport } from 'next';
import localFont from 'next/font/local';
import './globals.css';

const inter = localFont({ src: './fonts/InterVariable.ttf', variable: '--font-inter', weight: '100 900' });

export const metadata: Metadata = {
  title: 'pippo · Voice typing that runs on your computer',
  description: 'Hold Left Alt, speak, release. pippo turns your speech into text on your own computer and pastes it into the focused app. Free and open source. For Windows now, with macOS and Linux coming.',
  icons: { icon: [{ url: '/assets/pippo.svg', type: 'image/svg+xml' }] },
};

export const viewport: Viewport = { themeColor: '#ffffff' };

export default function RootLayout({ children }: { children: React.ReactNode }) {
  return (
    <html lang="en" className={inter.variable}>
      <body className="bg-canvas font-sans text-[17px] leading-relaxed text-ink antialiased">{children}</body>
    </html>
  );
}
