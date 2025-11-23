import { fetchData } from "./fetchData";
import { WithFetch } from "./WithFetch";

interface SystemStatus {
  temperature: number;
  hall: number;
  freeHeap: number;
  ntpSynchronized: boolean;
  now: number;
}

export function SystemStatus() {
  return (
    <>
      <WithFetch<SystemStatus> url="/api/systemStatus" refreshMs={1000}>
        {(status) => (
          <>
            <div className="mb-3">
              <label className="form-label">Temperature</label>
              <input
                type="text"
                className="form-control"
                value={status.temperature}
                disabled
              />
            </div>
            <div className="mb-3">
              <label className="form-label">Hall</label>
              <input
                type="text"
                className="form-control"
                value={status.hall}
                disabled
              />
            </div>
            <div className="mb-3">
              <label className="form-label">Free Heap</label>
              <input
                type="text"
                className="form-control"
                value={status.freeHeap}
                disabled
              />
            </div>
            <div className="mb-3">
              <label className="form-label">NTP Synchronized</label>
              <input
                type="text"
                className="form-control"
                value={status.ntpSynchronized ? "Yes" : "No"}
                disabled
              />
            </div>
            <div className="mb-3">
              <label className="form-label">Current Time</label>
              <input
                type="text"
                className="form-control"
                value={new Date(status.now * 1000).toLocaleString()}
                disabled
              />
            </div>
          </>
        )}
      </WithFetch>
      <button
        type="button"
        className="btn btn-primary mt-5"
        onClick={() => fetchData({ url: "/api/restart", method: "POST" })}
      >
        Restart
      </button>
    </>
  );
}
