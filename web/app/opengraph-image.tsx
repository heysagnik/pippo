import { readFile } from 'node:fs/promises';
import { ImageResponse } from 'next/og';

export const dynamic = 'force-static';
export const alt = 'pippo: talk instead of typing';
export const size = { width: 1200, height: 630 };
export const contentType = 'image/png';

export default async function Image() {
  const icon = await readFile('public/assets/pippo.svg', 'base64');
  return new ImageResponse(
    (
      <div style={{ width: '100%', height: '100%', display: 'flex', flexDirection: 'column', justifyContent: 'center', padding: 96, background: '#ffffff', color: '#111111' }}>
        <img src={`data:image/svg+xml;base64,${icon}`} width={112} height={112} alt="" />
        <div style={{ marginTop: 40, fontSize: 96, letterSpacing: -4 }}>Talk instead of typing</div>
        <div style={{ marginTop: 24, fontSize: 36, color: '#666666' }}>Free, open source voice typing that runs on your computer</div>
      </div>
    ),
    size,
  );
}
