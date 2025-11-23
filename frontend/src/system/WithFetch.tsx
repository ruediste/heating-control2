import { useMemo, type ReactNode } from "react";
import { Alert, Spinner } from "react-bootstrap";
import {
  type FetchDataArgs,
  useFetch,
  useFetchMulti,
  useLoader,
  type UseLoaderOptions,
} from "./fetchData";

export function WithData<T>({
  data,
  children,
}: {
  data: ReturnType<typeof useLoader<T>>;
  children?: (data: T, refresh: () => void) => ReactNode;
}) {
  if (data.state == "error")
    return <Alert variant="warning">Loading data failed</Alert>;
  if (data.state == "loaded") return children?.(data.data, data.refresh);
  return <Spinner />;
}

export function WithFetch<T>(
  props: FetchDataArgs &
    UseLoaderOptions<T> & {
      children?: (data: T, refresh: () => void) => ReactNode;
    }
) {
  const { refreshMs, children, ...args } = props;
  const data = useFetch<T>(args, undefined, { refreshMs });
  return <WithData<T> data={data} children={children} />;
}

export function WithFetchMulti<T extends any[]>(props: {
  args: { [key in keyof T]: FetchDataArgs };
  children?: (data: T, refresh: () => void) => ReactNode;
}) {
  const data = useFetchMulti<T>(props.args);
  return <WithData<T> data={data} children={props.children} />;
}
