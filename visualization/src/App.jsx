
import { useState, useCallback, useEffect, useRef } from "react";
import ForceGraph2D from "react-force-graph-2d";
import "./App.css";

const initialLayers = {
  packetTraffic: true,
  heartbeats: true,
  lsaPropagation: false,
  linkFailures: true,
  queueActivity: true,
  routingChanges: false,
};

function getConnectionCount(routerId, links) {
  return links.filter((link) => {
    const source =
      typeof link.source === "object" ? link.source.id : link.source;

    const target =
      typeof link.target === "object" ? link.target.id : link.target;

    return source === routerId || target === routerId;
  }).length;
}
function getNeighborDetails(routerId, links, nodes) {
  return links
    .filter((link) => {
      const source =
        typeof link.source === "object" ? link.source.id : link.source;

      const target =
        typeof link.target === "object" ? link.target.id : link.target;

      return source === routerId || target === routerId;
    })
    .map((link) => {
      const source =
        typeof link.source === "object" ? link.source.id : link.source;

      const target =
        typeof link.target === "object" ? link.target.id : link.target;

      const neighborId = source === routerId ? target : source;

      const neighbor = nodes.find((node) => node.id === neighborId);

      return {
        id: neighborId,
        name: neighbor?.name || `Router ${neighborId}`,
        distance: link.distance,
        bandwidthMbps: link.bandwidthMbps,
        active: link.active,
      };
    });
}

function App() {
    const [graphData, setGraphData] = useState({
  nodes: [],
  links: [],
});

const [events, setEvents] = useState([]);
const [eventLogMinimized, setEventLogMinimized] = useState(false);
const [activePackets, setActivePackets] = useState([]);
const [simulationPlaying, setSimulationPlaying] = useState(false);
const [playbackSpeed, setPlaybackSpeed] = useState(1);
const playbackSpeedRef = useRef(1);
const [activeHeartbeats, setActiveHeartbeats] = useState([]);
const [activeLSAs, setActiveLSAs] = useState([]);
const [simulationTime, setSimulationTime] = useState(0);
const [trafficStatistics, setTrafficStatistics] = useState([]);
const [engineConnected, setEngineConnected] = useState(false);
const [queueStatistics, setQueueStatistics] = useState([]);


useEffect(() => {
    playbackSpeedRef.current = playbackSpeed;
}, [playbackSpeed]);
useEffect(() => {
  fetch("/topology.json")
    .then((response) => {
      if (!response.ok) {
        throw new Error("Failed to load topology.json");
      }

      return response.json();
    })
    .then((data) => {
        setGraphData({
            nodes: data.routers,
            links: data.links,
        });
    })
    .catch((error) => {
      console.error("Topology loading error:", error);
    });
}, []);
  const [selectedRouter, setSelectedRouter] = useState(null);
  const [layers, setLayers] = useState(initialLayers);
  const [activeTab, setActiveTab] = useState("network");

  const toggleLayer = (layer) => {
    setLayers((current) => ({
      ...current,
      [layer]: !current[layer],
    }));
  };

  const handleNodeClick = useCallback((node) => {
    setSelectedRouter(node);
  }, []);

  const handleBackgroundClick = useCallback(() => {
    setSelectedRouter(null);
  }, []);
  useEffect(() => {
    const socket = new WebSocket("ws://localhost:9002");

    socket.onopen = () => {
        console.log("Connected to RouteForge C++ server.");
        setEngineConnected(true);
    };

    
    socket.onmessage = (event) => {
    try {
        const receivedData = JSON.parse(event.data);

        if (receivedData.type === "TRAFFIC_STATISTICS") {
            setTrafficStatistics(receivedData.loads);

            if (typeof receivedData.simulationTimeMs === "number") {
                setSimulationTime(receivedData.simulationTimeMs);
            }

            console.log("Received traffic statistics:", receivedData.loads);
            return;
        }
        if (receivedData.type === "QUEUE_STATISTICS") {
            setQueueStatistics(receivedData.interfaces);
            console.log("Received queue statistics:", receivedData.interfaces);
            return;
        }

        if (!Array.isArray(receivedData)) {
            console.warn("Unknown WebSocket message:", receivedData);
            return;
        }

        const receivedEvents = receivedData;
        const heartbeatEvents = receivedEvents.filter(
            (event) => event.type === "HEARTBEAT_SENT"
        );
        const lsaEvents = receivedEvents.filter(
            (event) => event.type === "LSA_RECEIVED"
        );
        const transmissionEvents = receivedEvents
        .filter((event) => event.type === "PACKET_TRANSMITTED")
        .sort((a, b) => a.timestampMs - b.timestampMs);

    const arrivalEvents = receivedEvents
        .filter((event) => event.type === "PACKET_ARRIVED")
        .sort((a, b) => a.timestampMs - b.timestampMs);

const visualDuration = 1000 / playbackSpeedRef.current;

    setActivePackets((previousPackets) => {
        let updatedPackets = [...previousPackets];

        // Sort transmissions into simulation order.
        const sortedTransmissions = [...transmissionEvents].sort(
            (a, b) => a.timestampMs - b.timestampMs
        );

        const usedArrivals = new Set();
        const packetHops = new Map();

        // Match every transmission with its corresponding arrival.
        sortedTransmissions.forEach((transmission) => {
            const arrivalIndex = arrivalEvents.findIndex(
                (arrival, index) =>
                    !usedArrivals.has(index) &&
                    arrival.packetID === transmission.packetID &&
                    arrival.loadID === transmission.loadID &&
                    arrival.linkID === transmission.linkID &&
                    arrival.timestampMs >= transmission.timestampMs
            );

            if (arrivalIndex === -1) return;

            usedArrivals.add(arrivalIndex);

            const packetKey =
                `${transmission.loadID}-${transmission.packetID}`;

            if (!packetHops.has(packetKey)) {
                packetHops.set(packetKey, []);
            }

            packetHops.get(packetKey).push({
                transmission,
                arrival: arrivalEvents[arrivalIndex]
            });
        });

        // Schedule each packet's hops one after another.
        packetHops.forEach((hops) => {
            const firstTransmission = hops[0].transmission;

            const existingHops = updatedPackets.filter(
                (packet) =>
                    packet.packetID === firstTransmission.packetID &&
                    packet.loadID === firstTransmission.loadID
            );

            // Continue after any hops already scheduled for this packet.
            let nextStartTime = Date.now();

            existingHops.forEach((packet) => {
                nextStartTime = Math.max(
                    nextStartTime,
                    packet.animationStartTime + visualDuration
                );
            });

            hops.forEach(({ transmission, arrival }) => {
                const alreadyScheduled = updatedPackets.some(
                    (packet) =>
                        packet.packetID === transmission.packetID &&
                        packet.loadID === transmission.loadID &&
                        packet.linkID === transmission.linkID &&
                        packet.simulationStartTime === transmission.timestampMs
                );

                if (alreadyScheduled) return;

                updatedPackets.push({
                    packetID: transmission.packetID,
                    loadID: transmission.loadID,
                    sourceRouterID: transmission.sourceRouterID,
                    destinationRouterID: transmission.destinationRouterID,
                    finalDestinationRouterID:
                        transmission.finalDestinationRouterID,
                    linkID: transmission.linkID,
                    simulationStartTime: transmission.timestampMs,
                    simulationEndTime: arrival.timestampMs,
                    animationStartTime: nextStartTime,
                    visualDuration: visualDuration
                });

                nextStartTime += visualDuration;
            });
        });

        return updatedPackets;
    });
    const heartbeatBatchStart = Date.now();
    setActiveHeartbeats((previousHeartbeats) => {
        const updatedHeartbeats = [...previousHeartbeats];

        heartbeatEvents.forEach((heartbeat) => {
            const alreadyScheduled = updatedHeartbeats.some(
                (item) =>
                    item.packetID === heartbeat.packetID &&
                    item.sourceRouterID === heartbeat.sourceRouterID &&
                    item.destinationRouterID === heartbeat.destinationRouterID &&
                    item.details === heartbeat.details &&
                    item.timestampMs === heartbeat.timestampMs
            );

            if (alreadyScheduled) return;

            updatedHeartbeats.push({
                packetID: heartbeat.packetID,
                sourceRouterID: heartbeat.sourceRouterID,
                destinationRouterID: heartbeat.destinationRouterID,
                details: heartbeat.details,
                timestampMs: heartbeat.timestampMs,
                animationStartTime:
                    heartbeatBatchStart +
                    (heartbeat.details === "Heartbeat response" ? 800 : 0),

                visualDuration: 800
            });
        });

        return updatedHeartbeats;
    });
    // Schedule LSA propagation animations.
    const lsaBatchStart = Date.now();

    setActiveLSAs((previousLSAs) => {
        const updatedLSAs = [...previousLSAs];

        lsaEvents.forEach((lsa, index) => {
            const alreadyScheduled = updatedLSAs.some(
                (item) =>
                    item.packetID === lsa.packetID &&
                    item.sourceRouterID === lsa.sourceRouterID &&
                    item.destinationRouterID === lsa.destinationRouterID &&
                    item.timestampMs === lsa.timestampMs
            );

            if (alreadyScheduled) return;

            updatedLSAs.push({
                packetID: lsa.packetID,
                sourceRouterID: lsa.sourceRouterID,
                destinationRouterID: lsa.destinationRouterID,
                timestampMs: lsa.timestampMs,
                details: lsa.details,

                // Slightly stagger LSAs to make propagation visible.
                animationStartTime: lsaBatchStart + index * 120,

                visualDuration: 700
            });
        });

        return updatedLSAs;
    });
        if (transmissionEvents.length > 0) {
            const earliestTimestamp = Math.min(
                ...transmissionEvents.map((event) => event.timestampMs)
            );

            setSimulationTime(earliestTimestamp);
            setSimulationPlaying(true);
        }

        console.log("Received from C++:", receivedEvents);

        setEvents((previousEvents) => [
        ...previousEvents,
        ...receivedEvents
        ]);

        setGraphData((previousData) => {
        let updatedLinks = [...previousData.links];

        receivedEvents.forEach((simulationEvent) => {
            if (
            simulationEvent.type === "LINK_FAILED" ||
            simulationEvent.type === "LINK_RESTORED"
            ) {
            updatedLinks = updatedLinks.map((link) =>
                link.id === simulationEvent.linkID
                ? {
                    ...link,
                    active: simulationEvent.type === "LINK_RESTORED"
                    }
                : link
            );
            }
        });

        return {
            ...previousData,
            links: updatedLinks
        };
        });

    } catch (error) {
        console.error("Failed to parse visualization events:", error);
    }
    };

    socket.onerror = (error) => {
        console.error("WebSocket error:", error);
        setEngineConnected(false);
    };

    socket.onclose = () => {
        console.log("Disconnected from RouteForge C++ server.");
        setEngineConnected(false);
    };

    return () => {
        socket.close();
    };
    }, []);

useEffect(() => {
    if (!simulationPlaying) return;

    const interval = setInterval(() => {
        setSimulationTime(
            (previousTime) => previousTime + 16 * playbackSpeed
        );
    }, 16);

    return () => clearInterval(interval);
}, [simulationPlaying, playbackSpeed]);
useEffect(() => {
    const animationInterval = setInterval(() => {
        const now = Date.now();

        setActivePackets((previousPackets) =>
            previousPackets.filter(
                (packet) =>
                    now < packet.animationStartTime + packet.visualDuration
            )
        );
    }, 100);

    return () => clearInterval(animationInterval);
}, []);
useEffect(() => {
    const heartbeatInterval = setInterval(() => {
        const now = Date.now();

        setActiveHeartbeats((previousHeartbeats) =>
            previousHeartbeats.filter(
                (heartbeat) =>
                    now <
                    heartbeat.animationStartTime +
                    heartbeat.visualDuration
            )
        );
    }, 100);

    return () => clearInterval(heartbeatInterval);
}, []);
useEffect(() => {
    const lsaInterval = setInterval(() => {
        const now = Date.now();

        setActiveLSAs((previousLSAs) =>
            previousLSAs.filter(
                (lsa) =>
                    now <
                    lsa.animationStartTime + lsa.visualDuration
            )
        );
    }, 100);

    return () => clearInterval(lsaInterval);
}, []);

const aggregateStatistics = trafficStatistics.reduce(
    (totals, load) => ({
        packetsScheduled:
            totals.packetsScheduled + load.packetsScheduled,

        packetsInjected:
            totals.packetsInjected + load.packetsInjected,

        packetsDelivered:
            totals.packetsDelivered + load.packetsDelivered,

        packetsDropped:
            totals.packetsDropped + load.packetsDropped,

        totalBytesDelivered:
            totals.totalBytesDelivered + load.totalBytesDelivered,

        totalLatencyMs:
            totals.totalLatencyMs +
            (load.averageLatencyMs * load.packetsDelivered),

        maximumLatencyMs:
            Math.max(totals.maximumLatencyMs, load.maximumLatencyMs)
    }),
    {
        packetsScheduled: 0,
        packetsInjected: 0,
        packetsDelivered: 0,
        packetsDropped: 0,
        totalBytesDelivered: 0,
        totalLatencyMs: 0,
        maximumLatencyMs: 0
    }
);

const deliveryRate =
    aggregateStatistics.packetsScheduled > 0
        ? (
            aggregateStatistics.packetsDelivered /
            aggregateStatistics.packetsScheduled
        ) * 100
        : 0;

const averageLatency =
    aggregateStatistics.packetsDelivered > 0
        ? aggregateStatistics.totalLatencyMs /
          aggregateStatistics.packetsDelivered
        : 0;

const totalQueuedPackets = queueStatistics.reduce(
    (total, item) => total + item.queuedPackets,
    0
);

const totalQueuedBytes = queueStatistics.reduce(
    (total, item) => total + item.queuedBytes,
    0
);

const activeTransmissions = queueStatistics.filter(
    (item) => item.transmitting
).length;

const congestedInterfaces = queueStatistics.filter(
    (item) => item.utilizationPercent >= 80
).length;

const getLinkQueueUtilization = (link) => {
    const matchingQueues = queueStatistics.filter(
        (item) => Number(item.linkID) === Number(link.id)
    );

    if (matchingQueues.length === 0) {
        return 0;
    }

    return Math.max(
        ...matchingQueues.map((item) => item.utilizationPercent)
    );
};
  return (
    <div className="app">
      <header className="topbar">
        <div className="brand">
          <div className="brand-icon">RF</div>
          <div>
            <h1>RouteForge</h1>
            <span>Network Simulation Environment</span>
          </div>
        </div>

        <div className="topbar-status">
          <span className="status-dot" />
          <span>Frontend Preview</span>
          <span className="version">v1.0</span>
        </div>
      </header>

      <div className="workspace">
        <aside className="left-panel">
          <div className="panel-section">
            <span className="section-label">NAVIGATION</span>

            <button
              className={`nav-button ${activeTab === "network" ? "active" : ""}`}
              onClick={() => setActiveTab("network")}
            >
              <span>◈</span> Network Overview
            </button>

            <button
              className={`nav-button ${activeTab === "simulation" ? "active" : ""}`}
              onClick={() => setActiveTab("simulation")}
            >
              <span>◷</span> Simulation
            </button>

            <button
              className={`nav-button ${activeTab === "statistics" ? "active" : ""}`}
              onClick={() => setActiveTab("statistics")}
            >
              <span>▥</span> Statistics
            </button>
          </div>

          <div className="panel-section">
            <span className="section-label">NETWORK STATUS</span>

            <div className="stat-card">
              <span>Routers</span>
              <strong>{graphData.nodes.length}</strong>
            </div>

            <div className="stat-card">
              <span>Connections</span>
              <strong>{graphData.links.length}</strong>
            </div>

            <div className="stat-card">
              <span>Active Links</span>
              <strong>
                {graphData.links.filter((link) => link.active).length} / {graphData.links.length}
              </strong>
            </div>
          </div>

          
            <div className="panel-section">
                <span className="section-label">SIMULATION</span>

                <div className="simulation-status">
                    <span
                        className={`status-dot ${engineConnected ? "active" : "inactive"}`}
                    />
                    
                    {engineConnected
                        ? "Connected to C++ engine"
                        : "Disconnected from C++ engine"}
                </div>
            </div>
        </aside>

        <main className="main-content">
            {activeTab === "network" && (
                <>
          <div className="graph-toolbar">
            <div>
              <h2>Network Topology</h2>
              <p>Interactive router and link visualization</p>
            </div>

            <div className="graph-legend">
              <span><i className="legend-router" /> Router</span>
              <span><i className="legend-link" /> Active link</span>
            </div>
          </div>
            <div className="playback-control">
                <label>Playback Speed: {playbackSpeed}x</label>

                <input
                    type="range"
                    min="0.25"
                    max="4"
                    step="0.25"
                    value={playbackSpeed}
                    onChange={(event) =>
                        setPlaybackSpeed(Number(event.target.value))
                    }
                />
            </div>
          <div className="graph-container">
            <ForceGraph2D
              graphData={graphData}
              backgroundColor="#0b1120"
              nodeId="id"
              nodeLabel="name"
              nodeRelSize={7}
              nodeColor={() => "#60a5fa"}
              linkColor={(link) => {
                if (!link.active) {
                    return "#ef4444";
                }

                if (!layers.queueActivity) {
                    return "#43ff53";
                }

                const utilization = getLinkQueueUtilization(link);

                if (utilization >= 80) {
                    return "#ef4444";
                }

                if (utilization >= 50) {
                    return "#eab308";
                }

                return "#43ff53";
            }}

            linkWidth={(link) => {
                if (!layers.queueActivity || !link.active) {
                    return 1.5;
                }

                const utilization = getLinkQueueUtilization(link);

                if (utilization >= 80) return 4;
                if (utilization >= 50) return 3;

                return 1.5;
            }}
             linkLabel={(link) => {
                const utilization = getLinkQueueUtilization(link);

                return `
                    Link ${link.id}
                    ${link.source.id || link.source} ↔ ${link.target.id || link.target}
                    Distance: ${link.distance} km
                    Bandwidth: ${link.bandwidthMbps} Mbps
                    Status: ${link.active ? "Active" : "Down"}
                    Queue Utilization: ${utilization.toFixed(1)}%
                `;
            }}
              onNodeClick={handleNodeClick}
              autoPauseRedraw={false}
              onBackgroundClick={handleBackgroundClick}
              nodeCanvasObject={(node, ctx, globalScale) => {
                const label = node.id;
                const fontSize = 12 / globalScale;

                ctx.beginPath();
                ctx.arc(node.x, node.y, 7, 0, 2 * Math.PI);
                ctx.fillStyle = "#60a5fa";
                ctx.fill();

                ctx.strokeStyle = "#bfdbfe";
                ctx.lineWidth = 1.5 / globalScale;
                ctx.stroke();

                ctx.font = `${fontSize}px Inter, sans-serif`;
                ctx.textAlign = "center";
                ctx.textBaseline = "top";
                ctx.fillStyle = "#e2e8f0";
                ctx.fillText(label, node.x, node.y + 11);
              }}
              
                onRenderFramePost={(ctx, globalScale) => {
                    // Draw data packets independently.
                    if (layers.packetTraffic) {
                        activePackets.forEach((packet) => {
                            const source = graphData.nodes.find(
                                (node) => node.id === packet.sourceRouterID
                            );

                            const destination = graphData.nodes.find(
                                (node) => node.id === packet.destinationRouterID
                            );

                            if (
                                !source ||
                                !destination ||
                                source.x == null ||
                                source.y == null ||
                                destination.x == null ||
                                destination.y == null ||
                                packet.simulationEndTime == null
                            ) {
                                return;
                            }

                            if (Date.now() < packet.animationStartTime) {
                                return;
                            }

                            const progress = Math.max(
                                0,
                                Math.min(
                                    (Date.now() - packet.animationStartTime) /
                                        packet.visualDuration,
                                    1
                                )
                            );

                            const x = source.x + (destination.x - source.x) * progress;
                            const y = source.y + (destination.y - source.y) * progress;

                            ctx.beginPath();
                            ctx.arc(x, y, 4 / globalScale, 0, 2 * Math.PI);

                            ctx.fillStyle = "#facc15";
                            ctx.shadowColor = "#facc15";
                            ctx.shadowBlur = 10;

                            ctx.fill();
                            ctx.shadowBlur = 0;
                        });
                    }

                    // Draw heartbeat requests and responses independently.
                    if (layers.heartbeats) {
                        activeHeartbeats.forEach((heartbeat) => {
                            const source = graphData.nodes.find(
                                (node) => node.id === heartbeat.sourceRouterID
                            );

                            const destination = graphData.nodes.find(
                                (node) => node.id === heartbeat.destinationRouterID
                            );

                            if (
                                !source ||
                                !destination ||
                                source.x == null ||
                                source.y == null ||
                                destination.x == null ||
                                destination.y == null
                            ) {
                                return;
                            }

                            const elapsed =
                                Date.now() - heartbeat.animationStartTime;

                            if (
                                elapsed < 0 ||
                                elapsed > heartbeat.visualDuration
                            ) {
                                return;
                            }

                            const progress = elapsed / heartbeat.visualDuration;

                            const x = source.x + (destination.x - source.x) * progress;
                            const y = source.y + (destination.y - source.y) * progress;

                            const isRequest =
                                heartbeat.details === "Heartbeat request";

                            ctx.beginPath();
                            ctx.arc(x, y, 3 / globalScale, 0, 2 * Math.PI);

                            ctx.fillStyle = isRequest ? "#22d3ee" : "#3b82f6";
                            ctx.shadowColor = ctx.fillStyle;
                            ctx.shadowBlur = 12;

                            ctx.fill();
                            ctx.shadowBlur = 0;
                        });
                    }
                    // Draw LSA propagation independently.
                    if (layers.lsaPropagation) {
                        activeLSAs.forEach((lsa) => {

                            const source = graphData.nodes.find(
                                (node) =>
                                    Number(node.id) === Number(lsa.sourceRouterID)
                            );

                            const destination = graphData.nodes.find(
                                (node) =>
                                    Number(node.id) === Number(lsa.destinationRouterID)
                            );

                            if (
                                !source ||
                                !destination ||
                                source.x == null ||
                                source.y == null ||
                                destination.x == null ||
                                destination.y == null
                            ) {
                                return;
                            }

                            const elapsed =
                                Date.now() - lsa.animationStartTime;

                            if (
                                elapsed < 0 ||
                                elapsed > lsa.visualDuration
                            ) {
                                return;
                            }

                            const progress = elapsed / lsa.visualDuration;

                            const x =
                                source.x + (destination.x - source.x) * progress;

                            const y =
                                source.y + (destination.y - source.y) * progress;

                            ctx.beginPath();
                            ctx.arc(x, y, 3.5 / globalScale, 0, 2 * Math.PI);

                            ctx.fillStyle = "#c084fc";
                            ctx.shadowColor = "#c084fc";
                            ctx.shadowBlur = 14;

                            ctx.fill();
                            ctx.shadowBlur = 0;
                        });
                    }
                }}

              cooldownTicks={100}
              enableNodeDrag={true}
            />
            <div className="graph-hint">
              Drag routers to reposition · Scroll to zoom · Click a router to inspect
            </div>
          </div>
                            
<div className={`event-log ${eventLogMinimized ? "minimized" : ""}`}>
  <div className="event-log-header">
    <h2>Simulation Event Log</h2>

    <button
      className="minimize-button"
      onClick={() => setEventLogMinimized((previous) => !previous)}
    >
      {eventLogMinimized ? "Expand ▲" : "Minimize ▼"}
    </button>
  </div>

  {!eventLogMinimized && (
    <div className="event-log-content">
      {events.length === 0 ? (
        <p>Waiting for simulation events...</p>
      ) : (
        [...events].reverse().map((event, index) => (
          <div
            className="event-entry"
            key={`${event.packetID}-${event.type}-${event.timestampMs}-${index}`}
          >
            <strong>{event.type}</strong>
            <p>Time: {event.timestampMs} ms</p>
            {event.routerID !== -1 && (
            <p>Router: {event.routerID}</p>
            )}

            {event.sourceRouterID !== -1 &&
            event.destinationRouterID !== -1 && (
            <p>
                Source: {event.sourceRouterID}
                {" → "}
                Destination: {event.destinationRouterID}
            </p>
            )}
            {event.linkID !== -1 && (
            <p>Link ID: {event.linkID}</p>
            )}

            {event.packetID !== -1 && (
            <p>Packet ID: {event.packetID}</p>
            )}
          </div>
        ))
      )}
    </div>
  )}
</div>
    </>
)}

{activeTab === "simulation" && (
    <div className="tab-content">
        <div className="tab-heading">
            <h2>Simulation</h2>
            <p>Monitor network activity and traffic processing.</p>
        </div>

        <div className="analytics-grid">
            <div className="analytics-card">
                <span>Traffic Loads</span>
                <strong>{trafficStatistics.length}</strong>
            </div>

            <div className="analytics-card">
                <span>Packets Scheduled</span>
                <strong>{aggregateStatistics.packetsScheduled}</strong>
            </div>

            <div className="analytics-card">
                <span>Packets Delivered</span>
                <strong>{aggregateStatistics.packetsDelivered}</strong>
            </div>

            <div className="analytics-card">
                <span>Packets Dropped</span>
                <strong>{aggregateStatistics.packetsDropped}</strong>
            </div>
        </div>

        <div className="event-log simulation-event-log">
            <div className="event-log-header">
                <h2>Simulation Event Log</h2>
                <span>{events.length} events</span>
            </div>

            <div className="event-log-content">
                {events.length === 0 ? (
                    <p>Waiting for simulation events...</p>
                ) : (
                    [...events].reverse().map((event, index) => (
                        <div
                            className="event-entry"
                            key={`${event.packetID}-${event.type}-${event.timestampMs}-${index}`}
                        >
                            <strong>{event.type}</strong>
                            <p>Time: {event.timestampMs} ms</p>

                            {event.routerID !== -1 && (
                                <p>Router: {event.routerID}</p>
                            )}

                            {event.sourceRouterID !== -1 &&
                             event.destinationRouterID !== -1 && (
                                <p>
                                    Source: {event.sourceRouterID}
                                    {" → "}
                                    Destination: {event.destinationRouterID}
                                </p>
                            )}

                            {event.linkID !== -1 && (
                                <p>Link ID: {event.linkID}</p>
                            )}

                            {event.packetID !== -1 && (
                                <p>Packet ID: {event.packetID}</p>
                            )}

                            {event.details && (
                                <p>{event.details}</p>
                            )}
                        </div>
                    ))
                )}
            </div>
        </div>

<div className="queue-monitor">
    <div className="queue-monitor-header">
        <div>
            <h2>Interface Queues</h2>
            <p>Outgoing packet queues across the network</p>
        </div>
        <span className="queue-count">
            {queueStatistics.length} Interfaces
        </span>
    </div>

    <div className="queue-summary">
        <div className="queue-summary-card">
            <span>Queued Packets</span>
            <strong>{totalQueuedPackets}</strong>
        </div>

        <div className="queue-summary-card">
            <span>Queued Data</span>
            <strong>
                {(totalQueuedBytes / 1024).toFixed(2)} KB
            </strong>
        </div>

        <div className="queue-summary-card">
            <span>Active Transmissions</span>
            <strong>{activeTransmissions}</strong>
        </div>

        <div className="queue-summary-card">
            <span>Congested Interfaces</span>
            <strong>{congestedInterfaces}</strong>
        </div>
    </div>

        <div className="queue-interface-list">
            {queueStatistics.length === 0 ? (
                <div className="empty-statistics">
                    Queue information will appear when the
                    simulator sends queue statistics.
                </div>
            ) : (
                queueStatistics.map((item) => (
                    <div
                        className="queue-interface-card"
                        key={`${item.routerID}-${item.linkID}`}
                    >
                        <div className="queue-interface-header">
                            <strong>
                                R{item.routerID} → R{item.neighborRouterID}
                            </strong>

                            <span className={
                                !item.linkActive
                                    ? "queue-status inactive"
                                    : item.utilizationPercent >= 80
                                    ? "queue-status congested"
                                    : item.transmitting
                                    ? "queue-status transmitting"
                                    : "queue-status idle"
                            }>
                                {!item.linkActive
                                    ? "Link Down"
                                    : item.utilizationPercent >= 80
                                    ? "Congested"
                                    : item.transmitting
                                    ? "Transmitting"
                                    : "Idle"}
                            </span>
                        </div>

                        <div className="queue-utilization-info">
                            <span>Queue Utilization</span>
                            <strong>
                                {item.utilizationPercent.toFixed(1)}%
                            </strong>
                        </div>

                        <div className="queue-progress-track">
                            <div
                                className={`queue-progress-fill ${
                                    item.utilizationPercent >= 80
                                        ? "high"
                                        : item.utilizationPercent >= 50
                                        ? "medium"
                                        : ""
                                }`}
                                style={{
                                    width: `${Math.min(
                                        100,
                                        item.utilizationPercent
                                    )}%`
                                }}
                            />
                        </div>

                        <div className="queue-interface-details">
                            <span>
                                Packets: <strong>{item.queuedPackets}</strong>
                            </span>

                            <span>
                                Data: <strong>
                                    {(item.queuedBytes / 1024).toFixed(2)} KB
                                </strong>
                            </span>

                            <span>
                                Dropped: <strong>{item.droppedPackets}</strong>
                            </span>
                        </div>
                    </div>
                ))
            )}
        </div>
    </div>

    </div>
)}

{activeTab === "statistics" && (
    <div className="tab-content">
        <div className="tab-heading">
            <h2>Traffic Statistics</h2>
            <p>Performance metrics collected directly from the C++ simulation engine.</p>
        </div>

        <div className="analytics-grid">
            <div className="analytics-card">
                <span>Packets Scheduled</span>
                <strong>{aggregateStatistics.packetsScheduled}</strong>
            </div>

            <div className="analytics-card">
                <span>Packets Delivered</span>
                <strong>{aggregateStatistics.packetsDelivered}</strong>
            </div>

            <div className="analytics-card">
                <span>Packets Dropped</span>
                <strong>{aggregateStatistics.packetsDropped}</strong>
            </div>

            <div className="analytics-card">
                <span>Delivery Rate</span>
                <strong>{deliveryRate.toFixed(2)}%</strong>
            </div>

            <div className="analytics-card">
                <span>Average Latency</span>
                <strong>{averageLatency.toFixed(3)} ms</strong>
            </div>

            <div className="analytics-card">
                <span>Maximum Latency</span>
                <strong>{aggregateStatistics.maximumLatencyMs.toFixed(3)} ms</strong>
            </div>

            <div className="analytics-card">
                <span>Bytes Delivered</span>
                <strong>
                    {aggregateStatistics.totalBytesDelivered.toLocaleString()} B
                </strong>
            </div>

            <div className="analytics-card">
                <span>Packets Injected</span>
                <strong>{aggregateStatistics.packetsInjected}</strong>
            </div>
        </div>

        <div className="statistics-table-section">
            <h2>Traffic Load Breakdown</h2>
            <p>Individual performance results for each generated traffic load.</p>

            {trafficStatistics.length === 0 ? (
                <p className="empty-statistics">
                    No traffic statistics available. Generate a traffic load to begin.
                </p>
            ) : (
                <div className="table-wrapper">
                    <table className="load-table">
                        <thead>
                            <tr>
                                <th>Load</th>
                                <th>Scheduled</th>
                                <th>Injected</th>
                                <th>Delivered</th>
                                <th>Dropped</th>
                                <th>Delivery Rate</th>
                                <th>Avg. Latency</th>
                            </tr>
                        </thead>

                        <tbody>
                            {trafficStatistics.map((load) => (
                                <tr key={load.loadID}>
                                    <td>#{load.loadID}</td>
                                    <td>{load.packetsScheduled}</td>
                                    <td>{load.packetsInjected}</td>
                                    <td>{load.packetsDelivered}</td>
                                    <td>{load.packetsDropped}</td>
                                    <td>{load.deliveryRate.toFixed(2)}%</td>
                                    <td>{load.averageLatencyMs.toFixed(3)} ms</td>
                                </tr>
                            ))}
                        </tbody>
                    </table>
                </div>
            )}
        </div>
    </div>
)}

          <div className="bottom-panel">
                <div>
                    <span className="section-label">SIMULATION CLOCK</span>
                    <strong>{Math.round(simulationTime / 1000)} s</strong>
                </div>

                <div>
                    <span className="section-label">PACKETS DELIVERED</span>
                    <strong>
                        {aggregateStatistics.packetsDelivered.toLocaleString()}
                    </strong>
                </div>

                <div>
                    <span className="section-label">PACKETS DROPPED</span>
                    <strong>
                        {aggregateStatistics.packetsDropped.toLocaleString()}
                    </strong>
                </div>

                <div>
                    <span className="section-label">ENGINE STATUS</span>
                    <strong className={engineConnected ? "connected" : "disconnected"}>
                        {engineConnected ? "Connected" : "Disconnected"}
                    </strong>
                </div>
            </div>
        </main>

        <aside className="right-panel">
          {selectedRouter ? (
            <>
              <div className="right-panel-heading">
                <span className="section-label">ROUTER INSPECTOR</span>
                <button
                  className="close-button"
                  onClick={() => setSelectedRouter(null)}
                >
                  ×
                </button>
              </div>

              <div className="router-identity">
                <div className="router-avatar">◈</div>
                <div>
                  <h2>{selectedRouter.id}</h2>
                  <span>{selectedRouter.name}</span>
                </div>
              </div>

              <div className="panel-section">
                <span className="section-label">ROUTER INFORMATION</span>
                <div className="detail-row">
                  <span>Router ID</span>
                  <strong>{selectedRouter.id}</strong>
                </div>
                <div className="detail-row">
                  <span>Connection count</span>
                  <strong>
                    {getConnectionCount(selectedRouter.id, graphData.links)}
                    <h3>Connected Routers</h3>
                    {getNeighborDetails(
                    selectedRouter.id,
                    graphData.links,
                    graphData.nodes
                    ).map((neighbor) => (
                    <div key={neighbor.id} className="neighbor-item">
                        <strong>{neighbor.name}</strong>

                        <p>Distance: {neighbor.distance} km</p>
                        <p>Bandwidth: {neighbor.bandwidthMbps} Mbps</p>
                        <p>Status: {neighbor.active ? "Active" : "Down"}</p>
                    </div>
                    ))}
                  </strong>
                </div>
                <div className="detail-row">
                  <span>Status</span>
                  <strong className="connected">Available</strong>
                </div>
              </div>

              <div className="panel-section">
                <span className="section-label">SIMULATION DATA</span>
                <p className="panel-description">
                  Routing tables, interface queues, and packet statistics will
                  appear here when connected to the C++ engine.
                </p>
              </div>
            </>
          ) : (
            <>
              <span className="section-label">ROUTER INSPECTOR</span>
              <div className="empty-inspector">
                <div className="empty-icon">◈</div>
                <h3>No router selected</h3>
                <p>Select a router on the graph to inspect its information.</p>
              </div>
            </>
          )}

          <div className="panel-section layers-section">
            <span className="section-label">VISUALIZATION LAYERS</span>
            <p className="panel-description">
                Choose which network activities should be displayed.
            </p>

            {[
                ["packetTraffic", "Packet traffic", "#facc15"],
                ["heartbeats", "Heartbeats", "#22d3ee"],
                ["lsaPropagation", "LSA propagation", "#c084fc"],
                ["linkFailures", "Link failures", "#ef4444"],
                ["queueActivity", "Queue activity", "#f97316"],
            ].map(([key, label, color]) => (
                <label className="layer-toggle" key={key}>
                <span className="layer-label">
                    <span
                    className="layer-color-indicator"
                    style={{ backgroundColor: color, boxShadow: `0 0 8px ${color}` }}
                    />
                    {label}
                </span>

                <input
                    type="checkbox"
                    checked={layers[key]}
                    onChange={() => toggleLayer(key)}
                />
                </label>
            ))}
            </div>
        </aside>
      </div>
    </div>
  );
}

export default App;
