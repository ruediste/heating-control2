import { WithFetch } from "./system/WithFetch";

export function Home() {
  return (
    <WithFetch<number[][]> url="/api/data" refreshMs={1000}>
      {(data) => (
        <div>
          Home
          {data.map((entry) => (
            <div>
              {new Date(entry[0] * 1000).toLocaleString()}
              {entry.slice(1).map((value, index) => (
                <span key={index}> {value}</span>
              ))}
            </div>
          ))}
        </div>
      )}
    </WithFetch>
  );
}
