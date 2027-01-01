import type { Metadata, Viewport } from 'next';
import localFont from 'next/font/local';
import { Analytics } from '@/components/analytics';
import './globals.css';
import { DESCRIPTION, REPO, DOWNLOAD, SITE_URL, TITLE } from './site';

const inter = localFont({ src: './fonts/InterVariable.ttf', variable: '--font-inter', weight: '100 900' });

export const metadata: Metadata = {
  metadataBase: new URL(SITE_URL),
  title: TITLE,
  description: DESCRIPTION,
  applicationName: 'pippo',
  authors: [{ name: 'Sagnik Sahoo' }],
  alternates: { canonical: '/' },
  openGraph: { type: 'website', siteName: 'pippo', title: TITLE, description: DESCRIPTION, url: '/', locale: 'en_US' },
  twitter: { card: 'summary_large_image', title: TITLE, description: DESCRIPTION },
};

export const viewport: Viewport = { themeColor: '#ffffff' };

const app = {
  '@context': 'https://schema.org',
  '@type': 'SoftwareApplication',
  name: 'pippo',
  description: DESCRIPTION,
  url: SITE_URL,
  applicationCategory: 'UtilitiesApplication',
  operatingSystem: 'Windows',
  downloadUrl: DOWNLOAD,
  license: `${REPO}/blob/main/LICENSE`,
  sameAs: [REPO],
  isAccessibleForFree: true,
  offers: { '@type': 'Offer', price: '0', priceCurrency: 'USD' },
  author: { '@type': 'Person', name: 'Sagnik Sahoo' },
  featureList: [
    'Hold Left Alt to dictate',
    'Speech recognition runs on your computer',
    '73 languages, detected for each dictation among installed models',
    'Types into the focused app',
    'Learns small spelling corrections',
  ],
};

export default function RootLayout({ children }: { children: React.ReactNode }) {
  return (
    <html lang="en" className={inter.variable}>
      <body className="bg-canvas font-sans text-[17px] leading-relaxed text-ink antialiased">
        {children}
        <Analytics />
        <script async defer src="https://diy-analytics.vercel.app/api/tracker.js?site-id=site_pff3s873lz59zvaw" />
        <script type="application/ld+json" dangerouslySetInnerHTML={{ __html: JSON.stringify(app) }} />
      </body>
    </html>
  );
}
