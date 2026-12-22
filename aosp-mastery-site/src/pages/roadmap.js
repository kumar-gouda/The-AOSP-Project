import React from 'react';
import Layout from '@theme/Layout';
import Heading from '@theme/Heading';
import BrowserOnly from '@docusaurus/BrowserOnly';
import Roadmap from '@site/src/components/Roadmap';

export default function RoadmapPage() {
  return (
    <Layout
      title="Visual Learning Roadmap"
      description="Interactive curriculum map showing the full learning path from C++17 systems fundamentals to kernel mastery and real hardware bring-up.">
      <main className="container margin-vert--lg">
        <Heading as="h1">Curriculum Roadmap</Heading>
        <p>
          The Hub-and-Spoke curriculum mapped across 19 units (18 spine phases plus Track B AAOS HMI).
          Track your personal progress, earned XP, and milestone deliverables across each tier and track.
        </p>
        <BrowserOnly fallback={<p>Loading roadmap…</p>}>
          {() => <Roadmap />}
        </BrowserOnly>
      </main>
    </Layout>
  );
}
