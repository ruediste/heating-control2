import {
  createContext,
  useCallback,
  useContext,
  useEffect,
  useState,
} from "react";
import { toast } from "react-toastify";

export type FetchDataArgs = {
  url: string;
  basicAuth?: { username: string; password: string };
  data?: Blob | any;
  method?: "GET" | "POST" | "PUT" | "DELETE";
  query?: { [key: string]: string | number | (string | number)[] };
};

export function serializeArray(values: any[]) {
  return values.map((x) => JSON.stringify(x));
}

export async function fetchDataRaw({
  url,
  basicAuth,
  data,
  method,
  query,
}: FetchDataArgs): Promise<Response> {
  let headers = new Headers();
  if (basicAuth)
    headers.set(
      "Authorization",
      "Basic " + btoa(basicAuth.username + ":" + basicAuth.password)
    );

  if (query) {
    var params = new URLSearchParams();
    Object.getOwnPropertyNames(query).forEach((key) => {
      var value = query[key];
      if (Array.isArray(value)) {
        value.forEach((v) => params.append(key, "" + v));
      } else return params.append(key, "" + value);
    });
    if (params.size > 0) url += "?" + params.toString();
  }
  if (data !== undefined && !(data instanceof Blob)) {
    headers.set("Content-Type", "application/json");
  }
  headers.set("Accept", "application/json");
  return await fetch(url, {
    headers,
    method: method ?? (data === undefined ? "GET" : "POST"),
    body: data instanceof Blob ? data : JSON.stringify(data),
  });
}

export async function fetchData<T>(args: FetchDataArgs): Promise<T> {
  const response = await fetchDataRaw(args);
  if (response.status === 204) {
    return undefined as any;
  }
  if (response.status >= 500 && response.status < 600) {
    const msg = "Request failed: " + response.statusText;
    toast.error(msg);
    throw new Error(msg);
  }
  return await response.json();
}

const globalRefreshCallbacks = new Set<() => void>();

export function useOnGlobalRefresh(onRefresh: () => void, deps: any[]) {
  const cb = useCallback(onRefresh, deps);
  useEffect(() => {
    globalRefreshCallbacks.add(cb);
    return () => {
      globalRefreshCallbacks.delete(cb);
    };
  }, [cb]);
}

export function globalRefresh() {
  globalRefreshCallbacks.forEach((x) => x());
}

export interface UseLoaderOptions<T> {
  refreshMs?: number;
}

export function useLoader<T>(
  load: () => Promise<T>,
  deps?: any[],
  options?: UseLoaderOptions<T>
) {
  const [refreshTrigger, setRefreshTrigger] = useState({});

  const [state, setState] = useState<
    { state: "loading" | "error" } | { state: "loaded"; data: T }
  >({ state: "loading" });

  useEffect(() => {
    let cancelled = false;
    (async () => {
      try {
        const tmp = await load();
        if (!cancelled) setState({ state: "loaded", data: tmp });
      } catch {
        setState({ state: "error" });
      }
    })();
    return () => {
      cancelled = true;
    };
  }, [refreshTrigger, ...(deps ?? [])]);

  useEffect(() => {
    if (options?.refreshMs) {
      const intervalId = setInterval(() => {
        setRefreshTrigger({});
      }, options.refreshMs);
      return () => clearInterval(intervalId);
    }
  }, [options?.refreshMs]);

  useOnGlobalRefresh(() => setRefreshTrigger({}), []);
  return { ...state, refresh: () => setRefreshTrigger({}) };
}

export function useFetch<T>(
  args: FetchDataArgs,
  deps?: any[],
  options?: UseLoaderOptions<T>
) {
  return useLoader(
    () => fetchData<T>(args),
    [
      args.url,
      ...(args.query ? Object.entries(args.query) : []),
      ...(deps ?? []),
    ],
    options
  );
}

export function useFetchMulti<T extends any[]>(args: {
  [key in keyof T]: FetchDataArgs;
}) {
  return useLoader<T>(
    () => Promise.all(args.map((arg) => fetchData<T>(arg))) as Promise<T>,
    args.flatMap((arg) => [arg.url])
  );
}
